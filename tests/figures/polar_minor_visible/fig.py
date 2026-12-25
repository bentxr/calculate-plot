# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rc(('xtick.minor', 'ytick.minor'), visible=True)
plt.rc('xtick.minor', ndivs=2)
plt.figure(figsize=(6, 3))
p = plt.subplot(1, 2, 1, projection='polar')
p.plot([0, 1, 2], [1, 2, 3])
q = plt.subplot(1, 2, 2, projection='polar')
q.plot([0, 1, 2], [1, 2, 3])
q.minorticks_on()
q.grid(True, which='both')

if __name__ == "__main__":
    plt.show()
