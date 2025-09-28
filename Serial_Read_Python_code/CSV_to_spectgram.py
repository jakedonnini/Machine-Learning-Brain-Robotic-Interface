import pandas as pd
import matplotlib.pyplot as plt
from scipy.signal import spectrogram
import numpy as np

# Load the CSV file
csv_file = r"C:\Users\jaked\Documents\ESE_3600\Final_Project\brainwave_data\right_1.csv"  # Update the path
data = pd.read_csv(csv_file)

# Extract ADC values
adc_values = data["ADC_Value"].values

# Define the sampling frequency (fs) based on timestamps
timestamps = data["Timestamp"].values
time_intervals = np.diff(timestamps)  # Calculate time differences
average_sampling_period = np.mean(time_intervals)  # Average sampling period
fs = 1 / average_sampling_period  # Sampling frequency in Hz

print(f"Calculated sampling frequency: {fs:.2f} Hz")

# Create the spectrogram
frequencies, times, Sxx = spectrogram(adc_values, fs=fs, nperseg=128, noverlap=64)

# Plot the spectrogram
plt.figure(figsize=(10, 6))
plt.pcolormesh(times, frequencies, 10 * np.log10(Sxx), shading='gouraud', cmap='viridis')
plt.colorbar(label='Power/Frequency (dB/Hz)')
plt.ylabel('Frequency [Hz]')
plt.xlabel('Time [sec]')
plt.title('Spectrogram of ADC Values')
plt.show()
