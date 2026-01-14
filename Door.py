from flask import Flask
import cv2
import face_recognition
import requests
import threading
import time
import os

app = Flask(__name__)

ESP32_IP = "192.168.126.XX"   # 🔴 IP ESP32
ESP32_CAM_URL = "http://192.168.126.YY:81/stream"

KNOWN_FACE_DIR = "known_faces"
known_encodings = []
known_names = []

face_active = False


for file in os.listdir(KNOWN_FACE_DIR):
    img = face_recognition.load_image_file(f"{KNOWN_FACE_DIR}/{file}")
    enc = face_recognition.face_encodings(img)[0]
    known_encodings.append(enc)
    known_names.append(os.path.splitext(file)[0])

print("✅ Loaded faces:", known_names)


def face_recognition_loop():
    global face_active

    cap = cv2.VideoCapture(ESP32_CAM_URL)
    start_time = time.time()

    while face_active and time.time() - start_time < 6:
        ret, frame = cap.read()
        if not ret:
            continue

        rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        faces = face_recognition.face_locations(rgb)
        encs = face_recognition.face_encodings(rgb, faces)

        for enc in encs:
            matches = face_recognition.compare_faces(known_encodings, enc, tolerance=0.45)
            name = "unknown"

            if True in matches:
                name = known_names[matches.index(True)]

            if name == "unknown":
                print("❌ Khuôn mặt KHÔNG KHỚP")
                requests.post(f"http://{ESP32_IP}/fail", timeout=2)
            else:
                print("✅ Nhận diện:", name)
                requests.post(
                    f"http://{ESP32_IP}/open",
                    json={"name": name},
                    timeout=2
                )

            face_active = False
            cap.release()
            return

    cap.release()
    face_active = False


# =========================
# ESP32 gọi
# =========================
@app.route("/start")
def start():
    global face_active
    if not face_active:
        face_active = True
        threading.Thread(target=face_recognition_loop).start()
    return "OK"

@app.route("/stop")
def stop():
    global face_active
    face_active = False
    return "STOPPED"


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
