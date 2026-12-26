# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
ax.text(0.5, 0.5, 'a', {'color': 'r', 'size': 20, 'ha': 'center'}, size=14)
fig.text(0.1, 0.9, 'b', fontdict={'family': 'serif', 'weight': 'bold'})
ax.set_title('t', fontdict={'fontsize': 8, 'color': 'g'}, color='b')
ax.set_xlabel('x', fontdict={'style': 'italic', 'size': 15})
ax.set_ylabel('y', fontdict={'rotation': 0}, labelpad=20)

if __name__ == "__main__":
    plt.show()
