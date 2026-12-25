# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.figure(figsize=(7, 3))
plt.style.use('ggplot')
plt.subplot(1, 2, 1)
plt.plot([1, 3, 2])
plt.hist([1, 1, 2, 3])
with plt.style.context(['dark_background', 'fast'], after_reset=True):
    plt.subplot(1, 2, 2)
    plt.plot([1, 3, 2])
    plt.title('dark')
plt.ylabel('after')

if __name__ == "__main__":
    plt.show()
