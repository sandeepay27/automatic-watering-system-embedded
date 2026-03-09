# AUTOMATIC WATERING SYSTEM

The Automated Plant Watering System is designed to simplify plant irrigation by automatically monitoring soil moisture levels and supplying water when necessary. The system utilizes the ESP8266 microcontroller as the main processing unit and integrates capacitive soil moisture sensors, relay modules, and water pumps to perform automated irrigation. 

The primary purpose of the system is to maintain appropriate soil moisture conditions without requiring continuous manual monitoring. By using sensor data and predefined moisture thresholds, the system can determine when plants require water and activate the irrigation mechanism accordingly. 

In addition to automation, the system also incorporates Wi-Fi connectivity, which enables remote monitoring and control. This allows users to access real-time system information and manage irrigation through a web-based interface. This chapter provides an overview of the system components, operational workflow, and the main functionalities of the developed solution. 

## System Components 

The Automated Plant Watering System is composed of several key hardware components that work together to ensure reliable operation. 

1. **ESP8266 Microcontroller**
The ESP8266 serves as the central controller of the system. It is a Wi-Fi-enabled microcontroller that processes sensor data, controls the relay modules, and communicates with the remote monitoring platform. 

2. **Soil Moisture Sensors**
Capacitive soil moisture sensors are used to measure the moisture level in the soil. These sensors detect the water content in the soil and send analog signals to the ESP8266. Compared to traditional resistive sensors, capacitive sensors are less prone to corrosion and provide more stable and long-lasting performance. 

3. **Relay Modules**
Relay modules act as electronic switches that allow the ESP8266 to control high-power devices such as water pumps. When the microcontroller detects that the soil moisture level is below the predefined threshold, it activates the relay to turn on the water pump. 

4. **Water Pumps**
Two DC water pumps are used in the system to deliver water to two separate plant sections. This arrangement allows the system to manage irrigation independently for different areas based on their specific soil moisture levels. 

5. **Power Supply**
A stable power supply is required to operate all components of the system, including the microcontroller, sensors, relay modules, and water pumps. 


## System Workflow 

![system workflow](system-workflow.png)