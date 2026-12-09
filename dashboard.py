import json
import streamlit as st
import paho.mqtt.client as mqtt

BROKER = "broker.hivemq.com"
TOPIC_CMD = "khetar/seed/command"
TOPIC_ALERT = "khetar/seed/alert"
TOPIC_TELEMETRY = "khetar/seed/telemetry"

st.set_page_config(
    page_title="Secure Agro-Bot | OT Security HMI",
    page_icon="🚜",
    layout="centered"
)

# બેકગ્રાઉન્ડમાં લાઈવ ડેટા અને એલર્ટ મેળવવા માટે
@st.cache_resource
def start_mqtt_listener():
    state = {
        "speed": 0,
        "valve": 0,
        "target": 500,
        "tank": 100,
        "status": "SAFE",
        "last_alert": "No security incidents detected."
    }

    def on_connect(client, userdata, flags, rc):
        client.subscribe(TOPIC_TELEMETRY)
        client.subscribe(TOPIC_ALERT)

    def on_message(client, userdata, msg):
        payload = msg.payload.decode()
        if msg.topic == TOPIC_TELEMETRY:
            try:
                data = json.loads(payload)
                state.update(data)
            except Exception:
                pass
        elif msg.topic == TOPIC_ALERT:
            state["last_alert"] = payload

    client = mqtt.Client()
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(BROKER, 1883, 60)
    client.loop_start()
    return state

live_data = start_mqtt_listener()

def send_mqtt_command(payload):
    client = mqtt.Client()
    client.connect(BROKER, 1883, 60)
    client.loop_start()
    info = client.publish(TOPIC_CMD, payload, qos=1)
    info.wait_for_publish()
    client.loop_stop()
    client.disconnect()

st.title("🚜 Secure Agro-Bot — Precision Seeding HMI")
st.caption("Operational Technology (OT) Security & Live Telemetry Dashboard")

st.markdown("---")

# Section 1: Live Machine Telemetry (2-Way Dashboard)
col_title, col_btn = st.columns([3, 1])
with col_title:
    st.subheader("1. Live Machine Telemetry")
with col_btn:
    st.button("🔄 Refresh Live")

m1, m2, m3, m4 = st.columns(4)
m1.metric("Tractor Speed", f"{live_data['speed']} km/h")
m2.metric("Valve Angle", f"{live_data['valve']}°")
m3.metric("Target Rate", f"{live_data['target']} g")
m4.metric("Seed Tank", f"{live_data['tank']}%")

# Seed Tank Progress Bar & Low Seed Alert
st.progress(int(live_data["tank"]) / 100)
if live_data["tank"] < 20:
    st.warning("⚠️ LOW SEED TANK ALERT: Seed level is below 20%! Please refill the hopper.")

# Live Security Alert Banner
if live_data["status"] == "ATTACK" or "ATTACK" in live_data["last_alert"]:
    st.error(f"🚨 OT SECURITY ALERT: {live_data['last_alert']}")
elif live_data["status"] == "ESTOP":
    st.error("🛑 SYSTEM HALTED: Emergency Stop (E-Stop) is active.")
else:
    st.success(f"🟢 System Status: {live_data['status']} | {live_data['last_alert']}")

st.markdown("---")

# Section 2: Target Seed Rate Control
st.subheader("2. Target Seed Rate Configuration")
target = st.number_input(
    "Set Target Seed Rate (grams per vigha):",
    min_value=100,
    max_value=2000,
    value=500,
    step=50
)

if st.button("Send Command to Machine", type="primary"):
    send_mqtt_command(str(target))
    st.info(f"Command dispatched: {target} g/vigha. Click 'Refresh Live' to verify.")

st.markdown("---")

# Section 3: Emergency Override (E-Stop)
st.subheader("3. Emergency Override (E-Stop)")
col1, col2 = st.columns(2)

with col1:
    if st.button("🚨 EMERGENCY STOP", type="primary", use_container_width=True):
        send_mqtt_command("ESTOP:ON")
        st.error("EMERGENCY STOP SENT! Valve locked at 0°.")

with col2:
    if st.button("✅ RESET / RESUME", use_container_width=True):
        send_mqtt_command("ESTOP:OFF")
        st.success("RESUME SENT! Normal operation restored.")