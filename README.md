# IoT-based-Smart-Irrigation-System
Arduino code for an IoT-based smart agriculture system. This script collects environmental data using sensors (e.g., soil moisture, temperature, humidity) and sends it to a cloud platform for monitoring and automation. Designed to support smart irrigation and real-time farm management

## Features
- The system reads data from the sensors (soil moisture sensor, ultrasonic sensor, DHT sensor)
- Sends the data to a cloud platform (i.e. Blynk) for remote monitoring
- Controls irrigation based on the soil moisture sensor threshold
- Alerts the water level based on the tank threshold 

## Hardware used
- ESP 32 Developement Board
- Ultrasonic Sensor (HC-SR04)
- DHT11 Temperature and Humidity Sensor
- Soil Moisture Sensor
- Buzzer
- Water Pump
- LCD Display (I2C)
- Jumper Wires
- Breadboard
- 5V Relay Module
- 5V 2A DC Adapter

## Software used
- Arduino IDE
- Blynk App

## Getting Started
- Firstly, test all the hardware components individually
- Conect all the sensors and modules as per the circuit diagram
- Upload the code using Arduino IDE
- Via Blynk, configure Wi-Fi credentials and API keys in the code
- Monitor and control the farm activities remotely!
