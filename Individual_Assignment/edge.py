from flask import Flask, render_template, request, jsonify, redirect, url_for
import serial
import time
import threading
import MySQLdb
import MySQLdb.cursors

# Initialize Flask app
app = Flask(__name__)

# Store and track system states
system_states = {
    'irrigation': False
}

# Store and track actuator states
actuators_states = {
    'water_pump': { 'state': False, 'start_time': 0, 'duration': 3 },
    'buzzer_light': {'state': False, 'start_time': 0, 'duration': 3 }
}

# Command bytes to be sent to Arduino
commands = {
    'pump_water': b"1",
    'pump_stop': b"2",
    'buzz_light': b"3",
    'buzz_stop': b"4"
}

# Default sensor thresholds
sensor_thresholds = {
    'water_level': 100,
    'soil_moisture': 10,
    'light_level': 50,
    'update_success': False
}

# Connect to MySQL database
def get_db_connection():
    return MySQLdb.connect(
        host='localhost',
        user='root',
        passwd='',
        db='arduino'
    )

# Read sensor data continuously from Arduino via serial
def read_sensor_data():
    while True:
        if arduino.in_waiting > 0:
            line = arduino.readline().decode('utf-8', errors='ignore').strip()
            parts = line.split(',')
            print(f"{parts} {system_states['irrigation']}") # Debugging: print raw sensor values
            if len(parts) == 3:
                try:
                    sensor_data = {
                        'water_level': int(parts[0]),
                        'soil_moisture': int(parts[1]),
                        'light_level': int(parts[2])
                    }
                    activate_actuators(sensor_data) # Apply logic based on values
                    insert_sensor_data(sensor_data) # Store in database
                except ValueError as e:
                    print(f"Error: Could not convert data to integers. {e}")

# Activate actuators based on sensor data
def activate_actuators(data):
    if system_states['irrigation']:
        # Water pump logic
        if data['soil_moisture'] <= sensor_thresholds['soil_moisture'] and data['water_level'] > sensor_thresholds['water_level'] and not actuators_states['water_pump']['state']:
            arduino.write(commands['pump_water'])
            actuators_states['water_pump']['state'] = True
            actuators_states['water_pump']['start_time'] = time.time()
        
        # Buzzer & light logic
        if data['water_level'] <= sensor_thresholds['water_level'] and not actuators_states['buzzer_light']['state']:
            arduino.write(commands['buzz_light'])
            actuators_states['buzzer_light']['state'] = True
            actuators_states['buzzer_light']['start_time'] = time.time()
    
    # Stop water pump after its duration
    if actuators_states['water_pump']['state']:
            elapsed = time.time() - actuators_states['water_pump']['start_time']
            if elapsed >= actuators_states['water_pump']['duration']:
                arduino.write(commands['pump_stop'])
                actuators_states['water_pump']['state'] = False
    
    # Stop buzzer & light after its duration
    if actuators_states['buzzer_light']['state']:
            elapsed = time.time() - actuators_states['buzzer_light']['start_time']
            if elapsed >= actuators_states['buzzer_light']['duration']:
                arduino.write(commands['buzz_stop'])
                actuators_states['buzzer_light']['state'] = False

# Insert sensor readings into database
def insert_sensor_data(data):
    try:
        conn = get_db_connection()
        cursor = conn.cursor()
        cursor.execute("""
            INSERT INTO sensor_readings (water_level, soil_moisture, light_level)
            VALUES (%s, %s, %s)
        """, (data['water_level'], data['soil_moisture'], data['light_level']))
        conn.commit()
        cursor.close()
        conn.close()
    except MySQLdb.Error as err:
        print(f"Error: {err}")

# Display Arduino Dashboard
@app.route('/')
def index():
    # Pass system states and sensor thresholds to the template for display
    return render_template('index.html', system_states=system_states, sensor_thresholds=sensor_thresholds)

# Return the latest sensor reading in JSON
@app.route('/sensor_data')
def sensor_data():
    try:
        conn = get_db_connection()
        cursor = conn.cursor(MySQLdb.cursors.DictCursor)
        cursor.execute("""
            SELECT water_level, soil_moisture, light_level, timestamp 
            FROM sensor_readings 
            ORDER BY timestamp DESC 
            LIMIT 1
        """)
        row = cursor.fetchone()
        cursor.close()
        conn.close()

        if row:
            # Add thresholds to response
            row['soil_moisture_threshold'] = sensor_thresholds['soil_moisture'];
            row['light_level_threshold'] = sensor_thresholds['light_level'];
            return jsonify(row)
        else:
            return jsonify({'error': 'No sensor data found'})

    except MySQLdb.Error as err:
        print(f"Error reading from database: {err}")
        return jsonify({'error': 'Database error'})

# Handle irrigation system ON/OFF toggle from the web interface
@app.route('/system_status', methods=['POST'])
def system_status():
    system = request.form['system']
    if system:
        if system == 'IRRIGATION_ON':
            system_states['irrigation'] = True
        elif system == 'IRRIGATION_OFF':
            system_states['irrigation'] = False

    return redirect(url_for('index'))

# Handle POST request to update sensor thresholds
@app.route('/update_thresholds', methods=['POST'])
def update_thresholds():
    sensor_thresholds['update_success'] = False
    if request.method == 'POST':
        sensor_thresholds['soil_moisture'] = int(request.form['soil_moisture'])
        sensor_thresholds['water_level'] = int(request.form['water_level'])
        sensor_thresholds['light_level'] = int(request.form['light_level'])
        sensor_thresholds['update_success'] = True

    return redirect(url_for('index'))

# App entry point
if __name__ == '__main__':
    # Open serial port for communication with Arduino
    arduino = serial.Serial('/dev/ttyS0', 9600, timeout = 1)
    arduino.reset_input_buffer()
    arduino.reset_output_buffer()
    arduino.flush()
    time.sleep(2) # Wait for Arduino to reset after serial connection

    # Start sensor data reading in a separate thread
    threading.Thread(target = read_sensor_data, daemon = True).start()

    # Run Flask web server
    app.run(host = '0.0.0.0', port = 8080, debug = True)