# science-fair
tracking code for module sensors along with ML notebook from Google Colab

This project aims to develop a low-cost sleep apnea screening device based on an ESP32 microcontroller with 3 sensor modules: MAX30102 for pulse and SpO2, INMP441 for microphone and audio detection, and MPU6050 for accelerometer and body position readings. The project will be combining the hardware aspect along with an ML model to reliably detect sleep apnea in real time. Offline Random Forest model validated (81.2% per-minute balanced accuracy, 0.855 overnight AHI correlation) and exported to C++ (apnea_model.h); all three sensors verified running concurrently on the ESP32. Will be constructing a 3-D printed case for the device to make it comfortable and visually appealing.
