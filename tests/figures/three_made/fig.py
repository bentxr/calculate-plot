# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[9, 9])
a0 = fig.add_subplot(3, 3, 1, projection='3d', elev=15, azim=-100, roll=5)
a0.view_init(azim=-40)
a1 = fig.add_subplot(3, 3, 2, projection='3d', proj_type='ortho', box_aspect=[2, 1, 1])
a2 = fig.add_subplot(3, 3, 3, projection='3d', focal_length=0.4, computed_zorder=False, xlabel='xx', zlim=[0, 5], title='made')
a3 = fig.add_subplot(3, 3, 4, projection='3d', sharex=a2, sharez=a2)
a3.set_xlim(2, 4)
a3.set_zlim(bottom=-1, top=3)
a4 = fig.add_subplot(3, 3, 5, projection='3d', shareview=a0)
a4.view_init(10, 20, share=True)
a5 = fig.add_subplot(3, 3, 6, projection='3d')
a5.shareview(a1)
a5.sharey(a3)
a5.set_ylim(ymin=5, ymax=7)
a6 = fig.add_subplot(3, 3, 7, projection='3d')
a6.set_title('low', y=1.0)
a6.view_init(20, 20, vertical_axis='x')
a6.set_box_aspect([1, 2, 3])
a7 = fig.add_subplot(3, 3, 8, projection='3d', facecolor='lightblue')
a7.set_axis_off()
a7.set_title('off')
a8 = fig.add_subplot(3, 3, 9, projection='3d')
a8.sharez(a3)
a8.invert_zaxis()
a8.set(xlabel='by set', zlabel='z', ylim=[3, 1])

if __name__ == "__main__":
    plt.show()
