"""
Project: Vision-Based Line Following Robot with Real-Time Color Detection
Author: Prathiksha P Poojary
Description:
This script captures the live video stream from the ESP32-CAM,
detects red, green, and blue colors using OpenCV,
and sends the detected color to the ESP32 motor controller.
"""


import cv2 
import numpy as np 
import requests 
# === CONFIGURATION === 
# ESP32-CAM video stream URL
ESP32_CAM_URL = "http://<ESP32_CAM_IP>:81/stream"

# ESP32 Controller IP Address
ESP_LINE_IP = "http://<ESP32_CONTROLLER_IP>" 
 
# To track if a color has been already handled 
handled_colors = { 
    "red": False, 
    "green": False, 
    "blue": False 
} 
def send_color(color):

    """
    Sends the detected color to the ESP32 controller.
    """
 
    try: 
        r = requests.get(f"{ESP_LINE_IP}/color?c={color}", timeout=2) 
        if r.status_code == 200: 
            print(f" Sent {color} to ESP32") 
        else: 
            print(f" ESP32 responded with status: {r.status_code}") 
    except requests.exceptions.Timeout: 
        print(f" Timeout when sending {color}. ESP might have received it.") 
    except requests.exceptions.RequestException as e: 
        print(f" Error sending {color}: {e}") 
def detect_color(frame):

    """
    Detects red, green, and blue colors in the frame.
    """
 
    hsv = cv2.cvtColor(frame, cv2.COLOR_BGR2HSV) 
    # RED mask 
    lower_red1 = np.array([0, 100, 100]) 
    upper_red1 = np.array([10, 255, 255]) 
    lower_red2 = np.array([160, 100, 100]) 
    upper_red2 = np.array([179, 255, 255]) 
    mask_red = cv2.inRange(hsv, lower_red1, upper_red1) | cv2.inRange(hsv, lower_red2, upper_red2) 
    # GREEN mask 
    lower_green = np.array([40, 70, 70]) 
    upper_green = np.array([80, 255, 255]) 
    mask_green = cv2.inRange(hsv, lower_green, upper_green) 
 # BLUE mask 
    lower_blue = np.array([100, 150, 0]) 
    upper_blue = np.array([140, 255, 255]) 
    mask_blue = cv2.inRange(hsv, lower_blue, upper_blue) 
    # Threshold area to confirm detection 
    if cv2.countNonZero(mask_red) > 5000 and not handled_colors["red"]: 
        handled_colors["red"] = True 
        send_color("red") 
    elif cv2.countNonZero(mask_green) > 5000 and not handled_colors["green"]: 
        handled_colors["green"] = True 
        send_color("green") 
    elif cv2.countNonZero(mask_blue) > 5000 and not handled_colors["blue"]: 
        handled_colors["blue"] = True 
        send_color("blue") 
def main():

    """
    Starts the ESP32-CAM video stream and performs
    real-time color detection.
    """
 
    cap = cv2.VideoCapture(ESP32_CAM_URL) 
    if not cap.isOpened(): 
        print(" Failed to connect to ESP32-CAM stream.") 
        return 
    print("Streaming started. Press 'q' to quit.") 
    while True: 
        ret, frame = cap.read() 
        if not ret: 
            print(" Frame not received. Check connection.") 
            continue 
        detect_color(frame) 
        cv2.imshow("ESP32-CAM Stream", frame) 
        if cv2.waitKey(1) & 0xFF == ord('q'): 
            break 
    cap.release() 
    cv2.destroyAllWindows() 
if __name__ == "__main__": 
    main() 