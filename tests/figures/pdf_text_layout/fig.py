# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(4.0, 3.0))
fig.text(0.1, 0.8, 'Serif AV', family='serif', size=14, rotation=30)
fig.text(0.1, 0.6, 'Mono', family='monospace', rotation=90, color='red')
fig.text(0.5, 0.7, 'Bold italic', weight='bold', style='italic', alpha=0.5)
fig.text(0.5, 0.5, 'two\nlines', family=['DejaVu Serif', 'DejaVu Sans'], size=9.5, bbox={'facecolor': 'yellow'})
fig.text(0.5, 0.2, 'Serif again', family='serif', color='C0')
fig.text(0.1, 0.2, 'italic', style='italic', rotation=180)

if __name__ == "__main__":
    plt.show()
