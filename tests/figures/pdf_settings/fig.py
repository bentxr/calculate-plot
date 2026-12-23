# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'pdf.compression': 0,
    'pdf.inheritcolor': True,
})
fig, ax = plt.subplots(figsize=(3.0, 2.0))
ax.imshow([[0.0, 1.0], [2.0, 3.0]])
ax.plot([0, 1], [0, 1], 'r-')
ax.set_title('$y$ inherited')

if __name__ == "__main__":
    plt.show()
