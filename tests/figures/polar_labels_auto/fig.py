# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, subplot_kw={'projection': 'polar'}, figsize=(8, 8))
axs[0, 0].set_rlabel_position(315)
axs[0, 0].tick_params(rotation='auto')
axs[0, 1].set_thetamin(15)
axs[0, 1].set_thetamax(140)
axs[0, 1].tick_params(rotation='auto')
axs[1, 0].set_thetamin(105)
axs[1, 0].set_thetamax(320)
axs[1, 0].set_theta_direction('clockwise')
axs[1, 0].tick_params(labelrotation=('auto', 20))
axs[1, 1].tick_params(axis='x', labelrotation=('default', 30))
axs[1, 1].tick_params(axis='y', labelrotation=['auto', 10])

if __name__ == "__main__":
    plt.show()
