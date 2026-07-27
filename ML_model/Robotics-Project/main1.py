import cv2
import torch
import torchvision
from torchvision import transforms
from torch import nn
from PIL import Image
import serial
from collections import deque
import time

# ==============================
# 0️⃣ SERIAL (ESP32)
# ==============================
ser = serial.Serial('COM12', 115200, timeout=1)  # 🔥 change COM if needed
time.sleep(2)

# ==============================
# 1️⃣ Device
# ==============================
device = "cuda" if torch.cuda.is_available() else "cpu"
print("Using device:", device)

# ==============================
# 2️⃣ Load CNN Model
# ==============================
model = torchvision.models.convnext_tiny(weights=None)

model.classifier[2] = nn.Linear(
    model.classifier[2].in_features, 2
)

model.load_state_dict(torch.load("cnn_best.pth", map_location=device))
model.to(device)
model.eval()

# ==============================
# 3️⃣ Transform
# ==============================
transform = transforms.Compose([
    transforms.Resize((224,224)),
    transforms.ToTensor(),
    transforms.Normalize([0.485,0.456,0.406],
                         [0.229,0.224,0.225])
])

classes = ["Aluminium", "Not Aluminium"]

# ==============================
# 4️⃣ Stability Buffer
# ==============================
history = deque(maxlen=10)
TRIGGER_THRESHOLD = 7
last_sent = None   # prevent spamming

# ==============================
# 5️⃣ Webcam
# ==============================
cap = cv2.VideoCapture(0)

while True:
    ret, frame = cap.read()
    if not ret:
        break

    h, w, _ = frame.shape

    # ROI
    x1, y1 = int(w*0.3), int(h*0.1)
    x2, y2 = int(w*0.7), int(h*0.6)   # 🔥 increased height
    roi = frame[y1:y2, x1:x2]

    if roi.size != 0:
        rgb = cv2.cvtColor(roi, cv2.COLOR_BGR2RGB)
        pil_img = Image.fromarray(rgb)

        input_tensor = transform(pil_img).unsqueeze(0).to(device)

        with torch.no_grad():
            output = model(input_tensor)
            probs = torch.softmax(output, dim=1)
            class_idx = probs.argmax().item()
            confidence = probs[0][class_idx].item()

        label = classes[class_idx]

        # ==============================
        # Stability Logic
        # ==============================
        if confidence > 0.7:
            history.append(class_idx)
        else:
            history.append(-1)

        aluminium_count = history.count(0)
        non_aluminium_count = history.count(1)

        # ==============================
        # SERIAL TRIGGER
        # ==============================
        if aluminium_count >= TRIGGER_THRESHOLD and last_sent != "A":
            print(">>> ALUMINIUM DETECTED → SEND A")
            ser.write(b'A')
            last_sent = "A"

        elif non_aluminium_count >= TRIGGER_THRESHOLD and last_sent != "N":
            print(">>> NON-ALUMINIUM DETECTED → SEND N")
            ser.write(b'N')
            last_sent = "N"

        # Reset when nothing stable
        if aluminium_count < 3 and non_aluminium_count < 3:
            last_sent = None

        # ==============================
        # VISUALS
        # ==============================
        if confidence < 0.7:
            label = "Uncertain"
            color = (0,255,255)
        else:
            color = (0,255,0) if label == "Aluminium" else (0,0,255)

        cv2.rectangle(frame, (x1,y1), (x2,y2), color, 3)

        text = f"{label} ({confidence:.2f})"
        cv2.putText(frame, text, (x1, y1-10),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.8, color, 2)

    cv2.imshow("ROI Aluminium Detection", frame)

    if cv2.waitKey(1) & 0xFF == 27:
        break

cap.release()
cv2.destroyAllWindows()
ser.close()