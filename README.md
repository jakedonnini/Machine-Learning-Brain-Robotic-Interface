
![car](https://github.com/user-attachments/assets/8778c1e4-ddb6-4a61-9db2-4d0dff068ab2)

# Machine-Learning-Brain-Robotic-Interface
ESE 3600 final project using ML to interoperate the EEG signals to control a robot car wirelessly
![brain_car](https://github.com/user-attachments/assets/303766bc-e626-4ec4-a6ea-07fa1c689add)

I trained a CNN on over 200 EEG data samples to move the car right, left and forward. The goal was to deploy it on a ESP32 using Tensorflow Lite Micro. I programed a RTOS to handle the ADC collection and infrance tasks at the same time. We were unable to replicate the spectrograms generated in python for training so due to time constrants we added a python script as a middle man. The ESP32 sent movemnt commands to another ESP32 on the robot car. This comuncated with an STM32 microcontroller over UART. The UART library, PID motor control loop and logic were all written in baremetal C.
