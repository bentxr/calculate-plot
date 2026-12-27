# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
ax.plot([0, 8], [0.02, 0.97])
ax.set_yscale('logit')
c = ax.contour([0, 1, 2, 3, 4, 5, 6, 7, 8], [-0.5, 0.05, 0.2, 0.35, 0.5, 0.65, 0.8, 0.95, 1.5], [[-3.0, -1.712, -1.029, -1.274, -2.33, -3.702, -4.743, -4.965, -4.263], [-2.2, -0.912, -0.229, -0.474, -1.53, -2.902, -3.943, -4.165, -3.463], [-1.4, -0.112, 0.571, 0.326, -0.73, -2.102, -3.143, -3.365, -2.663], [-0.6, 0.688, 1.371, 1.126, 0.07, -1.302, -2.343, -2.565, -1.863], [0.2, 1.488, 2.171, 1.926, 0.87, -0.502, -1.543, -1.765, -1.063], [1.0, 2.288, 2.971, 2.726, 1.67, 0.298, -0.743, -0.965, -0.263], [1.8, 3.088, 3.771, 3.526, 2.47, 1.098, 0.057, -0.165, 0.537], [2.6, 3.888, 4.571, 4.326, 3.27, 1.898, 0.857, 0.635, 1.337], [3.4, 4.688, 5.371, 5.126, 4.07, 2.698, 1.657, 1.435, 2.137]], levels=[-2, 0, 1.5, 3])
ax.clabel(c)

if __name__ == "__main__":
    plt.show()
