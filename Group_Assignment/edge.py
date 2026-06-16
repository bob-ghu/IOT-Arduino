# Import required libraries
from flask import Flask, render_template, request, jsonify, redirect, url_for, make_response
import paho.mqtt.publish as publish
import json
import serial
import time
import threading
import MySQLdb
import MySQLdb.cursors

# Initialize Flask app
app = Flask(__name__)

# Store and track system states
system_states = {
    'artifact_protection': True,
    'night_security': True
}

# Command bytes to be sent to Arduino
commands = {
    'servo_close': "SERVO_CLOSE\n",
    'servo_open': "SERVO_OPEN\n",
    'buzz_light': "BUZZ_LIGHT\n",
    'buzz_stop': "BUZZ_STOP\n",
    'artifact_on': "ARTIFACT_ON\n",
    'artifact_off': "ARTIFACT_OFF\n",
    'night_on': "NIGHT_ON\n",
    'night_off': "NIGHT_OFF\n"
}

# Default sensor thresholds
sensor_thresholds = {
    'distance': 10, # cm
    'light_level': 40,
    'water_level': 500
}

# Establish MySQL database connection
def get_db_connection():
    return MySQLdb.connect(
        host='localhost',
        user='root',
        passwd='',
        db='arduino'
    )

# Ensure database and table exist before using
def ensure_database():
    try:
        conn = get_db_connection()
        cursor = conn.cursor()
        cursor.execute("CREATE DATABASE IF NOT EXISTS arduino")
        cursor.execute("""
            CREATE TABLE IF NOT EXISTS sensor_readings (
                id INT AUTO_INCREMENT PRIMARY KEY,
                distance INT NOT NULL,
                light_level INT NOT NULL,
                water_level INT NOT NULL,
                timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            )
        """)
        cursor.execute("TRUNCATE TABLE sensor_readings")  # Clear previous data
        cursor.close()
        conn.close()
    except MySQLdb.Error as err:
        print(f"Error creating database: {err}")

# Read sensor data continuously from Arduino via serial
def read_sensor_data():
    global arduino
    while True:
        if arduino.in_waiting > 0:
            line = arduino.readline().decode('utf-8', errors='ignore').strip()
            parts = line.split(',')
            print(f"{parts}") # Debugging: print raw sensor values
            if len(parts) == 3:
                try:
                    sensor_data = {
                        'distance': int(parts[0]),
                        'light_level': int(parts[1]),
                        'water_level': int(parts[2])
                    }
                    activate_actuators()
                    insert_sensor_data(sensor_data)
                    send_to_thingsboard(sensor_data)
                except ValueError as e:
                    print(f"Error: Could not convert data to integers. {e}")
        time.sleep(0.1)

# Send commands to Arduino based on current system mode
def activate_actuators():
    if system_states['artifact_protection']:
        arduino.write(commands['artifact_on'].encode())
    else:
        arduino.write(commands['artifact_off'].encode())

    if system_states['night_security']:
        arduino.write(commands['night_on'].encode())
    else:
        arduino.write(commands['night_off'].encode())

# Insert sensor readings into database
def insert_sensor_data(data):
    try:
        conn = get_db_connection()
        cursor = conn.cursor()
        cursor.execute("""
            INSERT INTO sensor_readings (distance, light_level, water_level)
            VALUES (%s, %s, %s)
        """, (data['distance'], data['light_level'], data['water_level']))
        conn.commit()
        cursor.close()
        conn.close()
    except MySQLdb.Error as err:
        print(f"Error: {err}")

# Send telemetry data to ThingsBoard
def send_to_thingsboard(data):
    payload = json.dumps({
        "distance": data.get("distance"),
        "light_level": data.get("light_level"),
        "water_level": data.get("water_level")
    })
    try:
        publish.single(
            topic="v1/devices/me/telemetry",
            payload=payload,
            qos=1,
            hostname="192.168.229.207",
            port=1883,
            auth={'username': "Siew"}
        )
        print("Sent to ThingsBoard:", payload)
    except Exception as e:
        print("Failed to send to ThingsBoard:", e)

# Display Arduino Dashboard
@app.route('/')
def index():    
    response = make_response(render_template('index.html', system_states=system_states, sensor_thresholds=sensor_thresholds))
    response.headers['Cache-Control'] = 'no-store, no-cache, must-revalidate, max-age=0'
    return response

# Return the latest sensor reading in JSON
@app.route('/sensor_data')
def sensor_data():
    try:
        conn = get_db_connection()
        cursor = conn.cursor(MySQLdb.cursors.DictCursor)
        cursor.execute("""
            SELECT distance, light_level, water_level, timestamp 
            FROM sensor_readings 
            ORDER BY timestamp DESC 
            LIMIT 1
        """)
        row = cursor.fetchone()
        cursor.close()
        conn.close()

        if row:
            # Add thresholds to response
            row['light_level_threshold'] = sensor_thresholds['light_level'];
            row['water_level_threshold'] = sensor_thresholds['water_level'];
            return jsonify(row)
        else:
            return jsonify({'error': 'No sensor data found'})

    except MySQLdb.Error as err:
        print(f"Error reading from database: {err}")
        return jsonify({'error': 'Database error'})

# Handle toggles for system modes
@app.route('/system_status', methods=['POST'])
def system_status():
    system = request.form['system']
    if system:
        if system == 'ARTIFACT_PROTECTION_ON':
            system_states['artifact_protection'] = True
        elif system == 'ARTIFACT_PROTECTION_OFF':
            system_states['artifact_protection'] = False
        elif system == 'NIGHT_SECURITY_ON':
            system_states['night_security'] = True
        elif system == 'NIGHT_SECURITY_OFF':
            system_states['night_security'] = False

    return redirect(url_for('index'))

# Handle actuator commands
@app.route('/actuator_control', methods=['POST'])
def actuator_control():
    actuator = request.form['actuator']
    if actuator:
        if actuator == 'SERVO_CLOSE':
            arduino.write(commands['servo_close'].encode())
        elif actuator == 'SERVO_OPEN':
            arduino.write(commands['servo_open'].encode())
        elif actuator == 'BUZZ_LIGHT':
            arduino.write(commands['buzz_light'].encode())
        elif actuator == 'BUZZ_STOP':
            arduino.write(commands['buzz_stop'].encode())

    return redirect(url_for('index'))

# App entry point
if __name__ == '__main__':
    ensure_database() # Ensure database and table exist
    
    # Open serial port for communication with Arduino
    arduino = serial.Serial('/dev/ttyS0', 9600, timeout = 1)
    arduino.reset_input_buffer()
    arduino.flush()
    time.sleep(2) # Wait for Arduino to reset after serial connection

    # Start sensor data reading in a separate thread
    threading.Thread(target = read_sensor_data, daemon = True).start()

    # Run Flask web server
    app.run(host = '0.0.0.0', port = 8080, debug = True)