import tensorflow as tf
import numpy as np
import serial
import pandas as pd
from scipy.signal import spectrogram
import time

print("TensorFlow version:", tf.__version__)
print("NumPy version:", np.__version__)

TF_ENABLE_ONEDNN_OPTS=0

# Parameters
tflite_model_quantized = 'model_quantized_int8_new.tflite'
SAMPLE_SIZE = 200
NPERSEG = 54
NOVERLAP = 16
BAUD_RATE = 9600
PORT = 'COM18'  # Change this to the appropriate serial port
LABELS = ['forward', 'left', 'right']

# Load TensorFlow Lite model
interpreter = tf.lite.Interpreter(model_path=tflite_model_quantized)
interpreter.allocate_tensors()
input_details = interpreter.get_input_details()
output_details = interpreter.get_output_details()
input_scale, input_zero_point = input_details[0]['quantization']
output_scale, output_zero_point = output_details[0]['quantization']

def compute_spectrogram(timestamps, adc_values):
    time_diff = np.diff(timestamps)
    fs = 1 / np.median(time_diff)
    f, t, Sxx = spectrogram(adc_values, fs=fs, nperseg=NPERSEG, noverlap=NOVERLAP)
    Sxx = np.log(Sxx + 1e-10)
    return Sxx

def interpret(spect):
    # Preprocess input data
    sample_data = np.array(spect[np.newaxis, ...], dtype=np.float32)
    input_data_int8 = np.clip(sample_data / input_scale + input_zero_point, -128, 127).astype(np.int8)

    input_data_int8 = np.expand_dims(input_data_int8, axis=-1)

    # print(input_data_int8.shape)

    interpreter.set_tensor(input_details[0]['index'], input_data_int8)
    interpreter.invoke()

    # Get quantized output tensor
    output_data_int8 = interpreter.get_tensor(output_details[0]['index'])
    output_data_float = (output_data_int8.astype(np.float32) - output_zero_point) * output_scale
    print(output_data_float)
    guess = np.argmax(output_data_float)
    return guess

def main():
    with serial.Serial(PORT, BAUD_RATE, timeout=1) as ser:
        while True:
            timestamps = []
            adc_values = []

            print("Collecting data...")
            while len(adc_values) < SAMPLE_SIZE:
                line = ser.readline().decode('utf-8').strip()
                try:
                    timestamp, adc_value = map(float, line.split(","))
                    current_timestamp = time.time()  # Generate timestamp
                    timestamps.append(current_timestamp)
                    adc_values.append(adc_value)
                except ValueError:
                    continue

            # Compute spectrogram
            timestamps = np.array(timestamps)
            adc_values = np.array(adc_values)
            
            Sxx = compute_spectrogram(timestamps, adc_values)
            print(Sxx)

            # FILE_PATH = 'right_200.csv'
            # df = pd.read_csv(FILE_PATH)

            # Sxx = compute_spectrogram(df['Timestamp'], df['ADC_Value'])
            # # print(Sxx.shape)
            # print(Sxx)

            # Run inference
            guess = interpret(Sxx)
            print(f"Predicted: {LABELS[guess]} ({guess})")

            guess += 1

            # Send result back to Arduino
            ser.write(f"{guess}\n".encode('utf-8'))

if __name__ == '__main__':
    main()
