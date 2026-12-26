# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4), subplot_kw={'projection': 'polar'})
axs[0].plot([0, 1, 2, 3], [1, 2, 3, 2])
axs[0].set_thetamin(20)
axs[0].set_thetamax(130)
axs[0].tick_params(direction='inout', length=9, width=2, left=True, right=True, top=True, bottom=True)
axs[1].plot([0, 1, 2, 3], [1, 2, 3, 2])
axs[1].set_thetamin(20)
axs[1].set_thetamax(130)
axs[1].set_theta_direction(-1)
axs[1].set_theta_offset(0.6)
axs[1].tick_params(direction='inout', length=9, width=2, left=True, right=True, top=True, bottom=True)

if __name__ == "__main__":
    plt.show()
