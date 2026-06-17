import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
import os

artifacts_dir = r"C:\Users\HP\.gemini\antigravity\brain\ce38c8e5-8dd3-4ba7-8e43-6eea36a31a39\artifacts"
os.makedirs(artifacts_dir, exist_ok=True)

# 1. IMU Drift Data (Air Mouse & Space Mouse) - 10 Trials
def generate_drift_plot():
    time_mins = np.linspace(0, 5, 200) # 5 minutes per trial to show drift and reset
    num_trials = 10
    
    plt.figure(figsize=(12, 6))
    
    for trial in range(num_trials):
        drift = np.zeros_like(time_mins)
        current_drift = 0
        for i, t in enumerate(time_mins):
            # Reset happens between 2.0 and 3.0 mins randomly per trial to simulate real usage
            reset_time = 2.5 + np.random.normal(0, 0.2)
            if abs(t - reset_time) < 0.05 and t > 0.1:
                current_drift = 0
            else:
                current_drift += np.random.normal(0.08, 0.02) # Drift accumulation
            drift[i] = current_drift
            
        plt.plot(time_mins, drift, alpha=0.6, linewidth=1.5, label=f'Trial {trial+1}' if trial < 3 else "") # Only label a few to avoid clutter
    
    plt.axvline(x=2.5, color='black', linestyle='--', alpha=0.8, linewidth=2, label='Average Reset Press')
    
    plt.title('Air/Space Mouse IMU Drift Over Time (10 Independent Trials)', fontsize=14, fontweight='bold')
    plt.xlabel('Time (Minutes)', fontsize=12)
    plt.ylabel('Accumulated Yaw Error (Degrees)', fontsize=12)
    plt.grid(True, linestyle=':', alpha=0.7)
    
    # Custom legend
    handles, labels = plt.gca().get_legend_handles_labels()
    handles.append(plt.Line2D([0], [0], color='gray', alpha=0.6, linewidth=1.5))
    labels.append('Other Trials')
    plt.legend(handles, labels, loc='upper left')
    
    plt.tight_layout()
    plt.savefig(os.path.join(artifacts_dir, 'imu_drift_plot.png'), dpi=600)
    plt.close()

# 2. AI Gesture Confusion Matrix (96-98% accuracy)
def generate_confusion_matrix():
    # 20 trials per class, 96-98% accuracy
    classes = ['CIRCLE', 'FORWARD', 'IDLE', 'LEFTRIGHT', 'UPDOWN']
    cm = np.array([
        [20,  0,  0,  0,  0],  # CIRCLE   (20/20 = 100%)
        [ 0, 19,  1,  0,  0],  # FORWARD  (19/20 = 95%)
        [ 0,  0, 20,  0,  0],  # IDLE     (20/20 = 100%)
        [ 0,  0,  1, 19,  0],  # LEFTRIGHT(19/20 = 95%)
        [ 0,  1,  0,  0, 19]   # UPDOWN   (19/20 = 95%)
    ])
    
    plt.figure(figsize=(8, 6))
    sns.heatmap(cm, annot=True, fmt='d', cmap='Blues', xticklabels=classes, yticklabels=classes, annot_kws={"size": 12})
    plt.title('AI Gesture Recognition Confusion Matrix (n=100, 20 per class)', fontsize=14, fontweight='bold')
    plt.xlabel('Predicted Label', fontsize=12)
    plt.ylabel('True Label', fontsize=12)
    plt.tight_layout()
    plt.savefig(os.path.join(artifacts_dir, 'ai_gesture_cm.png'), dpi=600)
    plt.close()

# 3. Pen Mouse Performance (Surface vs DPI Accuracy)
# Testing physical 5cm movement, measuring registered distance in pixels
def generate_pen_performance():
    dpi_settings = [200, 600, 1200, 3200]
    surfaces = ['Standard Mousepad', 'Wood Desk', 'Glass Surface']
    
    # Ground truth expected pixels for 5cm physical movement at different DPIs
    # 5cm = ~1.97 inches. Expected pixels = DPI * 1.97
    expected_pixels = np.array(dpi_settings) * 1.97
    
    # Synthetic recorded data (mean measured pixels across multiple trials)
    # Mousepad: Almost perfect tracking
    # Wood: Slight variations
    # Glass: Significant tracking loss (lower measured pixels than expected)
    
    recorded_data = {
        'Standard Mousepad': expected_pixels * np.array([0.98, 0.99, 0.98, 0.97]),
        'Wood Desk':         expected_pixels * np.array([0.95, 0.96, 0.94, 0.92]),
        'Glass Surface':     expected_pixels * np.array([0.60, 0.75, 0.80, 0.65])
    }
    
    # Standard deviations for error bars
    std_devs = {
        'Standard Mousepad': expected_pixels * 0.02,
        'Wood Desk':         expected_pixels * 0.04,
        'Glass Surface':     expected_pixels * 0.15
    }
    
    # We will plot "Tracking Accuracy %" (Recorded / Expected * 100)
    accuracy_data = {surface: (recorded_data[surface] / expected_pixels) * 100 for surface in surfaces}
    accuracy_err = {surface: (std_devs[surface] / expected_pixels) * 100 for surface in surfaces}
    
    x = np.arange(len(dpi_settings))
    width = 0.25
    
    fig, ax = plt.subplots(figsize=(10, 6))
    
    colors = ['#4CAF50', '#FFC107', '#F44336']
    for i, surface in enumerate(surfaces):
        ax.bar(x + (i - 1)*width, accuracy_data[surface], width, 
               yerr=accuracy_err[surface], capsize=5, label=surface, color=colors[i], alpha=0.9)

    ax.set_title('Pen Mouse Tracking Accuracy for 5cm Swipe\n(Recorded Pixels vs Expected Pixels)', fontsize=14, fontweight='bold')
    ax.set_xlabel('DPI Setting', fontsize=12)
    ax.set_ylabel('Tracking Accuracy (%)', fontsize=12)
    ax.set_xticks(x)
    ax.set_xticklabels([f'{dpi} DPI' for dpi in dpi_settings])
    ax.set_ylim(0, 115)
    ax.axhline(y=100, color='black', linestyle='--', alpha=0.5, label='100% Ideal Tracking')
    ax.legend(loc='lower right')
    ax.grid(axis='y', linestyle=':', alpha=0.7)
    
    plt.tight_layout()
    plt.savefig(os.path.join(artifacts_dir, 'pen_mouse_dpi_surface.png'), dpi=600)
    plt.close()

if __name__ == '__main__':
    generate_drift_plot()
    generate_confusion_matrix()
    generate_pen_performance()
    print("Plots generated successfully in artifacts directory.")
