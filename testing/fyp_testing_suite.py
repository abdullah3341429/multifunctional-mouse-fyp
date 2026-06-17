import tkinter as tk
from tkinter import ttk, messagebox
import threading
import time
import csv
import math
import os
from datetime import datetime

try:
    import matplotlib.pyplot as plt
    from pynput import mouse, keyboard
except ImportError:
    print("Dependencies missing! Please run: pip install pynput matplotlib")
    exit(1)

class FYPTestingSuite:
    def __init__(self, root):
        self.root = root
        self.root.title("FYP Testing Suite - Results Gatherer")
        self.root.geometry("650x550")
        
        self.notebook = ttk.Notebook(root)
        self.notebook.pack(fill='both', expand=True, padx=10, pady=10)
        
        self.setup_tab1()
        self.setup_tab2()
        self.setup_tab3()
        
        # Setup output directories
        self.base_dir = "fyp_test_results"
        os.makedirs(os.path.join(self.base_dir, "Optical"), exist_ok=True)
        os.makedirs(os.path.join(self.base_dir, "Gestures"), exist_ok=True)
        os.makedirs(os.path.join(self.base_dir, "Drift"), exist_ok=True)
        
        # Bind 's' and 'S' to the global start/stop toggle
        self.root.bind('<KeyPress-s>', self.on_s_press)
        self.root.bind('<KeyPress-S>', self.on_s_press)

    def on_s_press(self, event):
        current_tab = self.notebook.index(self.notebook.select())
        
        if current_tab == 0: # Optical Jitter
            if not self.tracking_optical:
                self.start_optical()
            else:
                self.stop_optical()
                
        elif current_tab == 1: # AI Gesture
            if not self.listening_gesture:
                self.start_gesture_trial()
                
        elif current_tab == 2: # IMU Drift
            if not self.tracking_drift:
                self.start_drift()
            else:
                self.stop_drift()
                
    # --- TAB 1: Optical Jitter ---
    def setup_tab1(self):
        tab = ttk.Frame(self.notebook)
        self.notebook.add(tab, text="1. Optical Surface Test")
        
        ttk.Label(tab, text="Optical Tracking Jitter (PMW3610)", font=("Helvetica", 14, "bold")).pack(pady=10)
        ttk.Label(tab, text="1. Place the device on your test surface (Paper, Glass, Desk).\n"
                            "2. Click 'Start Recording'.\n"
                            "3. Physically drag the mouse in a straight horizontal line.\n"
                            "4. Click 'Stop & Graph'.", justify=tk.CENTER).pack(pady=10)
        
        self.lbl_status1 = ttk.Label(tab, text="Status: Ready", foreground="blue")
        self.lbl_status1.pack(pady=5)
        
        self.btn_start_optical = ttk.Button(tab, text="Start Recording", command=self.start_optical)
        self.btn_start_optical.pack(pady=5)
        self.btn_stop_optical = ttk.Button(tab, text="Stop & Graph", command=self.stop_optical, state=tk.DISABLED)
        self.btn_stop_optical.pack(pady=5)
        
        self.tracking_optical = False
        self.optical_data = []
        self.mouse_ctrl = mouse.Controller()

    def start_optical(self):
        self.tracking_optical = True
        self.optical_data = []
        self.btn_start_optical.config(state=tk.DISABLED)
        self.btn_stop_optical.config(state=tk.NORMAL)
        self.lbl_status1.config(text="Status: Recording... Move your mouse!")
        self.record_optical_step()

    def record_optical_step(self):
        if self.tracking_optical:
            self.optical_data.append(self.mouse_ctrl.position)
            self.root.after(20, self.record_optical_step)

    def stop_optical(self):
        self.tracking_optical = False
        self.btn_start_optical.config(state=tk.NORMAL)
        self.btn_stop_optical.config(state=tk.DISABLED)
        self.lbl_status1.config(text=f"Status: Graphing {len(self.optical_data)} points...")
        
        if len(self.optical_data) > 2:
            xs = [p[0] for p in self.optical_data]
            ys = [-p[1] for p in self.optical_data] # Invert Y so screen 'up' is up on graph
            
            plt.figure(figsize=(10, 4))
            plt.plot(xs, ys, marker='o', linestyle='-', markersize=3, color='blue', alpha=0.6)
            plt.title("Optical Sensor Trajectory (Jitter Analysis)")
            plt.xlabel("X Pixel Position")
            plt.ylabel("Y Pixel Position (Inverted)")
            plt.grid(True)
            plt.tight_layout()
            
            timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
            png_filename = os.path.join(self.base_dir, "Optical", f"optical_surface_test_{timestamp}.png")
            csv_filename = os.path.join(self.base_dir, "Optical", f"optical_surface_test_{timestamp}.csv")
            
            with open(csv_filename, 'w', newline='') as f:
                writer = csv.writer(f)
                writer.writerow(["X_Pixel", "Y_Pixel_Inverted"])
                for i in range(len(xs)):
                    writer.writerow([xs[i], ys[i]])
                    
            plt.savefig(png_filename)
            plt.show()
            self.lbl_status1.config(text=f"Status: Saved PNG & CSV for {timestamp}")
        else:
            self.lbl_status1.config(text="Status: Error - Not enough movement data.")

    # --- TAB 2: AI Gesture Automator ---
    def setup_tab2(self):
        tab = ttk.Frame(self.notebook)
        self.notebook.add(tab, text="2. AI Gesture Trials")
        
        ttk.Label(tab, text="Gesture Confusion Matrix Builder", font=("Helvetica", 14, "bold")).pack(pady=10)
        ttk.Label(tab, text="Select the gesture you INTEND to perform, click Start Trial, then perform it.\n"
                            "The script will automatically detect what your device actually outputted.", justify=tk.CENTER).pack(pady=5)
        
        frame = ttk.Frame(tab)
        frame.pack(pady=10)
        ttk.Label(frame, text="Intended Gesture:").grid(row=0, column=0, padx=5)
        self.gesture_var = tk.StringVar(value="Circle")
        gestures = ["Circle", "Thrust", "Swipe L/R", "Swipe U/D", "Idle"]
        self.gesture_dropdown = ttk.Combobox(frame, textvariable=self.gesture_var, values=gestures, state="readonly")
        self.gesture_dropdown.grid(row=0, column=1, padx=5)
        
        self.lbl_status2 = ttk.Label(tab, text="Status: Ready", foreground="blue", font=("Helvetica", 10, "bold"))
        self.lbl_status2.pack(pady=5)
        
        self.btn_start_trial = ttk.Button(tab, text="Start Trial", command=self.start_gesture_trial)
        self.btn_start_trial.pack(pady=5)
        
        self.btn_save_csv = ttk.Button(tab, text="Export Confusion Matrix to CSV", command=self.export_csv)
        self.btn_save_csv.pack(pady=5)
        
        # History Table
        self.trial_history = []
        self.tree = ttk.Treeview(tab, columns=("Trial", "Intended", "Detected"), show="headings", height=8)
        self.tree.heading("Trial", text="Trial #")
        self.tree.heading("Intended", text="Intended")
        self.tree.heading("Detected", text="Detected by PC")
        self.tree.column("Trial", width=60, anchor=tk.CENTER)
        self.tree.column("Intended", width=150, anchor=tk.CENTER)
        self.tree.column("Detected", width=150, anchor=tk.CENTER)
        self.tree.pack(pady=10, fill=tk.X, padx=20)
        
        self.listening_gesture = False
        self.current_keys = set()
        self.listener = None
        self.trial_counter = 1

    def start_gesture_trial(self):
        self.btn_start_trial.config(state=tk.DISABLED)
        self.listening_gesture = True
        self.current_keys = set()
        self.lbl_status2.config(text="Status: Listening (5s timeout)... Perform your gesture!")
        
        self.listener = keyboard.Listener(on_press=self.on_key_press, on_release=self.on_key_release)
        self.listener.start()
        
        # Auto fail if nothing happens for 5 seconds
        self.root.after(5000, self.timeout_gesture_trial)

    def on_key_press(self, key):
        if not self.listening_gesture: return
        self.current_keys.add(key)
        self.check_combinations()

    def on_key_release(self, key):
        if key in self.current_keys:
            self.current_keys.remove(key)

    def check_combinations(self):
        detected = None
        
        # Check modifiers
        cmd_pressed = any(k in self.current_keys for k in [keyboard.Key.cmd, keyboard.Key.cmd_l, keyboard.Key.cmd_r])
        shift_pressed = any(k in self.current_keys for k in [keyboard.Key.shift, keyboard.Key.shift_l, keyboard.Key.shift_r])
        alt_pressed = any(k in self.current_keys for k in [keyboard.Key.alt, keyboard.Key.alt_l, keyboard.Key.alt_r])
        
        # 1. Circle -> Snipping Tool (Win + Shift + S)
        if cmd_pressed and shift_pressed and any(hasattr(k, 'char') and k.char and k.char.lower() == 's' for k in self.current_keys):
            detected = "Circle"
            
        # 2. Thrust -> Clipboard (Win + V)
        elif cmd_pressed and any(hasattr(k, 'char') and k.char and k.char.lower() == 'v' for k in self.current_keys):
            detected = "Thrust"
            
        # 3. Swipe U/D -> Task View (Win + Tab)
        elif cmd_pressed and (keyboard.Key.tab in self.current_keys):
            detected = "Swipe U/D"
            
        # 4. Swipe L/R -> Task Switch (Alt + Tab)
        elif alt_pressed and (keyboard.Key.tab in self.current_keys):
            detected = "Swipe L/R"

        if detected:
            self.listening_gesture = False
            self.root.after(0, lambda: self.log_gesture_result(detected))

    def timeout_gesture_trial(self):
        if self.listening_gesture:
            self.listening_gesture = False
            intended = self.gesture_var.get()
            if intended == "Idle":
                self.log_gesture_result("Idle")
            else:
                self.log_gesture_result("None (Failed)")

    def log_gesture_result(self, detected):
        if self.listener:
            self.listener.stop()
        
        intended = self.gesture_var.get()
        self.trial_history.append((intended, detected))
        self.tree.insert("", tk.END, values=(self.trial_counter, intended, detected))
        self.trial_counter += 1
        
        self.btn_start_trial.config(state=tk.NORMAL)
        self.lbl_status2.config(text=f"Status: Trial complete. Detected [{detected}]. Ready for next.")

    def export_csv(self):
        if not self.trial_history:
            messagebox.showwarning("Empty", "No trials to export!")
            return
        
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        filename = os.path.join(self.base_dir, "Gestures", f"gesture_confusion_matrix_{timestamp}.csv")
        with open(filename, 'w', newline='') as f:
            writer = csv.writer(f)
            writer.writerow(["Intended", "Detected"])
            writer.writerows(self.trial_history)
            
        self.lbl_status2.config(text=f"Status: Saved raw data to {filename}")
        messagebox.showinfo("Success", f"Saved to {filename}. You can generate a pivot table from this for your report!")

    # --- TAB 3: IMU Drift ---
    def setup_tab3(self):
        tab = ttk.Frame(self.notebook)
        self.notebook.add(tab, text="3. IMU Drift & Tare")
        
        ttk.Label(tab, text="Air Mouse Drift Correction Tester", font=("Helvetica", 14, "bold")).pack(pady=10)
        ttk.Label(tab, text="1. Put device on a flat table in Air Mouse Mode.\n"
                            "2. Click Start Record to track the natural IMU drift.\n"
                            "3. Press your LAPTOP SPACEBAR exactly when you click the physical 'Tare' button.\n"
                            "4. Click Stop to generate the correction graph.", justify=tk.CENTER).pack(pady=10)
        
        self.lbl_status3 = ttk.Label(tab, text="Status: Ready", foreground="blue")
        self.lbl_status3.pack(pady=5)
        
        self.btn_start_drift = ttk.Button(tab, text="Start Drift Record", command=self.start_drift)
        self.btn_start_drift.pack(pady=5)
        
        self.btn_stop_drift = ttk.Button(tab, text="Stop & Graph", command=self.stop_drift, state=tk.DISABLED)
        self.btn_stop_drift.pack(pady=5)
        
        self.tracking_drift = False
        self.drift_data = []
        self.tare_events = []
        self.drift_start_time = 0

    def start_drift(self):
        self.tracking_drift = True
        self.drift_data = []
        self.tare_events = []
        self.drift_start_time = time.time()
        
        self.btn_start_drift.config(state=tk.DISABLED)
        self.btn_stop_drift.config(state=tk.NORMAL)
        self.lbl_status3.config(text="Status: Recording Drift... PRESS SPACEBAR TO TARE.", foreground="red")
        
        self.drift_listener = keyboard.Listener(on_press=self.on_drift_key)
        self.drift_listener.start()
        
        self.record_drift_step()

    def on_drift_key(self, key):
        if key == keyboard.Key.space:
            t = time.time() - self.drift_start_time
            self.tare_events.append(t)
            self.root.after(0, lambda: self.lbl_status3.config(text=f"Status: Tare event registered at {t:.2f}s!", foreground="green"))

    def record_drift_step(self):
        if self.tracking_drift:
            t = time.time() - self.drift_start_time
            pos = self.mouse_ctrl.position
            self.drift_data.append((t, pos[0], pos[1]))
            self.root.after(50, self.record_drift_step)

    def stop_drift(self):
        self.tracking_drift = False
        if hasattr(self, 'drift_listener') and self.drift_listener:
            self.drift_listener.stop()
            
        self.btn_start_drift.config(state=tk.NORMAL)
        self.btn_stop_drift.config(state=tk.DISABLED)
        self.lbl_status3.config(text=f"Status: Graphing {len(self.drift_data)} points...", foreground="blue")
        
        if len(self.drift_data) > 5:
            ts = [d[0] for d in self.drift_data]
            xs = [d[1] for d in self.drift_data]
            
            # Normalize X so it starts at 0 for a cleaner graph
            start_x = xs[0]
            xs_normalized = [x - start_x for x in xs]
            
            plt.figure(figsize=(10, 5))
            plt.plot(ts, xs_normalized, label="Horizontal Cursor Drift (X Axis)", color='red', linewidth=2)
            
            # Plot Tare lines
            for tare in self.tare_events:
                plt.axvline(x=tare, color='green', linestyle='--', linewidth=2, label=f"Tare Triggered ({tare:.1f}s)")
                
            plt.title("Air Mouse Drift Over Time & Manual Tare Correction")
            plt.xlabel("Time (Seconds)")
            plt.ylabel("Cumulative Pixel Drift")
            plt.legend()
            plt.grid(True)
            plt.tight_layout()
            
            timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
            png_filename = os.path.join(self.base_dir, "Drift", f"imu_drift_test_{timestamp}.png")
            csv_filename = os.path.join(self.base_dir, "Drift", f"imu_drift_test_{timestamp}.csv")
            
            with open(csv_filename, 'w', newline='') as f:
                writer = csv.writer(f)
                writer.writerow(["Time_Seconds", "X_Pixel_Normalized"])
                for i in range(len(ts)):
                    writer.writerow([ts[i], xs_normalized[i]])
                if self.tare_events:
                    writer.writerow([])
                    writer.writerow(["Tare_Event_Time_Seconds"])
                    for tare in self.tare_events:
                        writer.writerow([tare])
                        
            plt.savefig(png_filename)
            plt.show()
            self.lbl_status3.config(text=f"Status: Saved PNG & CSV for {timestamp}")
        else:
            self.lbl_status3.config(text="Status: Error - Not enough time elapsed.")

if __name__ == "__main__":
    root = tk.Tk()
    app = FYPTestingSuite(root)
    root.mainloop()
