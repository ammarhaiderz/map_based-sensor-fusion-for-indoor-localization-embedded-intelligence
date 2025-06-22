
# Final calibration bundle:
# 1. Applies Option 3 (best) or Option 2 fallback
# 2. Saves calibration to JSON and NPZ
# 3. Provides reusable apply_calibration() function
# 4. Plug-and-play ready for yaw estimation

import numpy as np
import pandas as pd
import json
from sklearn.preprocessing import StandardScaler
from numpy.linalg import inv, eigh

# --- Load your latest magnetometer calibration session ---
df = pd.read_csv("imu_log_20250620_220734.csv")  # Replace with actual filename
mag = df[['magX', 'magY', 'magZ']].to_numpy()

# --- Option 2: Offset + Scale Normalization ---
offset2 = np.mean(mag, axis=0)
scaler = StandardScaler()
scaler.fit(mag - offset2)
scale_matrix = np.diag(1.0 / scaler.scale_)

# --- Option 3: Full Ellipsoid Fit (Robust) ---
def fit_ellipsoid(mag):
    D = np.hstack((mag[:,0:1]**2, mag[:,1:2]**2, mag[:,2:3]**2,
                   2*mag[:,1:2]*mag[:,2:3], 2*mag[:,0:1]*mag[:,2:3],
                   2*mag[:,0:1]*mag[:,1:2],
                   2*mag[:,0:1], 2*mag[:,1:2], 2*mag[:,2:3]))
    D = np.hstack((D, np.ones((mag.shape[0], 1))))
    _, _, V = np.linalg.svd(D.T @ D)
    params = V[-1]
    A = np.array([[params[0], params[5], params[4]],
                  [params[5], params[1], params[3]],
                  [params[4], params[3], params[2]]])
    b = np.array([params[6], params[7], params[8]])
    offset = -inv(A) @ b
    eigvals, eigvecs = eigh(A)
    transform = eigvecs @ np.diag(1.0 / np.sqrt(np.abs(eigvals))) @ eigvecs.T
    return offset.tolist(), transform.tolist()

offset3, transform3 = fit_ellipsoid(mag)

# --- Save to JSON and NPZ ---
calibration = {
    "option2": {
        "offset": offset2.tolist(),
        "scale_matrix": scale_matrix.tolist()
    },
    "option3": {
        "offset": offset3,
        "transform": transform3
    }
}

with open("/mnt/data/final_magnetometer_calibration.json", "w") as f:
    json.dump(calibration, f, indent=4)

np.savez("/mnt/data/final_magnetometer_calibration.npz",
         offset2=offset2, scale_matrix=scale_matrix,
         offset3=np.array(offset3), transform3=np.array(transform3))

# --- Function to Apply Calibration (anywhere in your code) ---
def apply_calibration(mag_data, offset, transform):
    return np.dot((mag_data - offset), np.array(transform).T)

