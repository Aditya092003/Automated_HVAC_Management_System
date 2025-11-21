import requests
import time

# ThingSpeak configuration
READ_API_KEY = "LF05VDN1K1F2T73E"
WRITE_API_KEY = "990OJU634SKZURNX"
CHANNEL_ID = "2924115"

# Tolerance for ideal temperature range
TEMP_TOLERANCE = 1.0

# To keep track of the latest entry
last_entry_id = None

def read_latest_data():
    url = f"https://api.thingspeak.com/channels/{CHANNEL_ID}/feeds.json?api_key={READ_API_KEY}&results=1"
    response = requests.get(url)

    if response.status_code == 200:
        feeds = response.json()['feeds'][0]
        entry_id = int(feeds['entry_id'])

        field1 = feeds.get('field1')
        field2 = feeds.get('field2')

        if field1 is None or field2 is None:
            print("[WARNING] One or both temperature fields are missing in the latest entry.")
            return None, None, None

        try:
            room_temp = float(field1)
            person_temp = float(field2)
            return entry_id, room_temp, person_temp
        except ValueError:
            print("[ERROR] Could not convert fields to float.")
            return None, None, None
    else:
        print("[ERROR] Failed to fetch data from ThingSpeak.")
        return None, None, None

def write_control_status(heater, cooler):
    url = f"https://api.thingspeak.com/update?api_key={WRITE_API_KEY}&field3={heater}&field4={cooler}"
    response = requests.get(url)

    if response.status_code == 200 and response.text != "0":
        print(f"[UPDATE] Heater: {heater}, Cooler: {cooler} sent to ThingSpeak.")
    else:
        print("[ERROR] Failed to send control status.")

def control_hvac_logic(room_temp, person_temp):
    temp_diff = person_temp - room_temp

    if temp_diff > TEMP_TOLERANCE:
        # Person is hotter → Turn on cooler
        write_control_status(heater=0, cooler=1)
    elif temp_diff < -TEMP_TOLERANCE:
        # Person is colder → Turn on heater
        write_control_status(heater=1, cooler=0)
    else:
        # Ideal temp → Turn off both
        write_control_status(heater=0, cooler=0)

def main():
    global last_entry_id
    while True:
        entry_id, room_temp, person_temp = read_latest_data()
        if entry_id is not None and entry_id != last_entry_id:
            print("[INFO] New data received. Processing...")
            last_entry_id = entry_id
            control_hvac_logic(room_temp, person_temp)
        else:
            print("[WAITING] No new data yet.")
        time.sleep(10)  # Check every 10 seconds

if __name__ == "__main__":
    main()
