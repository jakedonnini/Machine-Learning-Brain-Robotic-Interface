import serial
import time
import csv
import os

# Define serial port and baud rate
SERIAL_PORT = 'COM18'  # Replace with your port, e.g., COM3 for Windows
BAUD_RATE = 9600
serial_conn = serial.Serial(SERIAL_PORT, BAUD_RATE)

# File counters
counters = {'forward': 101, 'right': 101, 'left': 101, 'nothing': 1}
current_label = None
current_data = []

# Mapping labels to file names
label_to_name = {1: "forward", 2: "right", 3: "left", 0: "nothing"}

# Specify the existing folder path
folder_name = r"C:\Users\jaked\Documents\ESE_3600\Final_Project\brainwave_data"

def save_to_csv(label, data):
    # Build the file name
    file_name = os.path.join(folder_name, f"{label}_{counters[label]}.csv")
    counters[label] += 1

    # Save data to CSV
    with open(file_name, mode='w', newline='') as file:
        writer = csv.writer(file)
        writer.writerow(["Timestamp", "ADC_Value"])
        writer.writerows(data)
    print(f"Saved file: {file_name}")

try:
    while True:
        # Read a line from the serial port
        if serial_conn.in_waiting > 0:
            line = serial_conn.readline().decode('utf-8').strip()
            print(f"Received: {line}")
            try:
                _, adc_str, _, label_str = line.split()
                adc_value = int(adc_str)
                label = int(label_str)
                
                # Start a new file if label changes
                if label != current_label:
                    if current_label is not None and current_data:
                        # Save current data to a CSV file
                        if current_label != 0: # don't save the file if the label is 0
                            save_to_csv(label_to_name[current_label], current_data)
                    # Reset data for the new label
                    current_data = []
                    current_label = label

                # Append timestamped ADC value to current data
                current_data.append([time.time(), adc_value])
                
            except ValueError:
                print("Invalid data format received")
            
        time.sleep(0.01)  # Small delay for stable serial reading

except KeyboardInterrupt:
    print("Exiting...")
    # Final save in case there's remaining data
    if current_label is not None and current_data:
        save_to_csv(label_to_name[current_label], current_data)
    serial_conn.close()
