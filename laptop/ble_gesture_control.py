import cv2
import mediapipe as mp
import serial
import time

# Change this to the Bluetooth serial port assigned on your computer.
BLUETOOTH_COM_PORT = "COM11"
BAUD_RATE = 115200

def main():
    ser = serial.Serial(BLUETOOTH_COM_PORT, BAUD_RATE, timeout=1)
    time.sleep(2)
    mp_hands = mp.solutions.hands
    mp_draw = mp.solutions.drawing_utils
    hands = mp_hands.Hands(
        static_image_mode=False,
        max_num_hands=1,
        min_detection_confidence=0.7,
        min_tracking_confidence=0.7,
    )
    cap = cv2.VideoCapture(0)
    if not cap.isOpened():
        ser.close()
        raise RuntimeError("Could not open webcam.")

    last_command = ""
    try:
        while True:
            success, frame = cap.read()
            if not success:
                break
            frame = cv2.flip(frame, 1)
            result = hands.process(cv2.cvtColor(frame, cv2.COLOR_BGR2RGB))
            command, label = "", "Show 0-3 fingers"
            if result.multi_hand_landmarks:
                hand = result.multi_hand_landmarks[0]
                mp_draw.draw_landmarks(frame, hand, mp_hands.HAND_CONNECTIONS)
                fingers = sum(
                    hand.landmark[tip].y < hand.landmark[tip - 2].y
                    for tip in (8, 12, 16, 20)
                )
                mapping = {
                    0: ("0", "ALL OFF"),
                    1: ("1", "LIGHT 1 ON"),
                    2: ("2", "LIGHT 2 ON"),
                    3: ("3", "FAN ON"),
                }
                command, label = mapping.get(fingers, ("", "NO COMMAND"))
                if command and command != last_command:
                    ser.write((command + "\n").encode("ascii"))
                    last_command = command
            else:
                last_command = ""
            cv2.putText(frame, label, (20, 50), cv2.FONT_HERSHEY_SIMPLEX, 1,
                        (0, 255, 0), 2)
            cv2.imshow("Gesture Home Automation", frame)
            if cv2.waitKey(1) == 27:
                break
    finally:
        cap.release()
        ser.close()
        hands.close()
        cv2.destroyAllWindows()

if __name__ == "__main__":
    main()
