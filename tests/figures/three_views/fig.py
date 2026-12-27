# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[9, 9])
a0 = fig.add_subplot(3, 3, 1, projection='3d')
a0.view_init(elev=20, azim=35)
a0.set_box_aspect([1, 2, 3], zoom=0.8)
a1 = fig.add_subplot(3, 3, 2, projection='3d')
a1.view_init(elev=-25, azim=130, roll=15)
a1.set_proj_type('ortho')
a2 = fig.add_subplot(3, 3, 3, projection='3d')
a2.view_init(elev=90, azim=0)
a3 = fig.add_subplot(3, 3, 4, projection='3d')
a3.view_init(elev=0, azim=0)
a4 = fig.add_subplot(3, 3, 5, projection='3d')
a4.view_init(elev=0, azim=-90)
a4.set_proj_type('ortho')
a5 = fig.add_subplot(3, 3, 6, projection='3d')
a5.view_init(elev=40, azim=200, vertical_axis='y')
a6 = fig.add_subplot(3, 3, 7, projection='3d')
a6.view_init(elev=10, azim=-70, vertical_axis='x')
a7 = fig.add_subplot(3, 3, 8, projection='3d')
a7.view_init(elev=120, azim=20)
a7.set_proj_type('ortho')
a8 = fig.add_subplot(3, 3, 9, projection='3d')
a8.view_init(elev=30, azim=300)
a8.set_proj_type('persp', focal_length=0.3)

if __name__ == "__main__":
    plt.show()
