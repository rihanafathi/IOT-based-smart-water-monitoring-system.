🌊 IoT Water Level Monitoring & Pump Control System

An IoT-based smart water level monitoring system that allows real-time monitoring of tank levels, leak detection, and automated pump control via Blynk IoT App.

🔑 Features

✅ Real-Time Water Level Monitoring – View water level data on your mobile app
✅ Automated Pump Control – Turns pump ON/OFF based on configurable thresholds
✅ Manual Control Mode – Control pump manually from the app
✅ Leak Detection – Alerts when water is detected outside the tank
✅ Critical Alerts – Notifies when water reaches extremely low levels
✅ Buzzer Alerts – On-site audible notifications

🛠️ Hardware Used
•	ESP8266 NodeMCU (WiFi-enabled microcontroller)
•	HC-SR04 Ultrasonic Sensor (Water level measurement)
•	FC-37 Rain Sensor (Leak detection)
•	Relay Module (Pump control)
•	Buzzer (Alert system)
•	12V Water Pump
•	Jumper Wires, Breadboard, Power Supply


📱 Software & Libraries
•	Arduino IDE (Programming ESP8266)

•	Blynk IoT Platform (Cloud + Mobile App)
•	Libraries Used:
•	ESP8266WiFi.h
•	BlynkSimpleEsp8266.h

⚙️ System Workflow
•	Ultrasonic sensor measures water level inside the tank.
•	ESP8266 sends data to Blynk Cloud every 2 seconds.
•	If water level < threshold → pump turns ON (unless manual override).
•	If water leak detected → alert notification sent + buzzer activated.
•	User can monitor everything in real time and control pump manually from the app.


📸 Project Demo
Prototype	Mobile App	Alerts

	
🧑‍💻 Code
You can find the full Arduino source code in https://github.com/rihanafathi/IOT-based-smart-water-monitoring-system./tree/main

🚀 Future Improvements

💧 Integration with Google Sheets / Firebase for data logging
🌦️ Adding weather API to optimize pump usage during rainy days
🔌 Solar-powered system for rural or off-grid applications
📽️ Demo Video

📺 Watch on LinkedIn-www.linkedin.com/in/fathima-rihana

👩‍💻 Contributors
Fathima Rihana – Developer & Researcher
