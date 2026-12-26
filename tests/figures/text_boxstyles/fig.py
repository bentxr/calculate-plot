# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(6, 5))
fig.text(0.1, 0.1, 'square', size=9, rotation=0, bbox={'boxstyle': 'square,pad=0.5', 'fc': 'C0', 'ec': 'k', 'alpha': 0.4})
fig.text(0.4, 0.1, 'circle', size=10, rotation=10, bbox={'boxstyle': 'circle', 'fc': 'C1', 'ec': 'k', 'alpha': 0.4})
fig.text(0.7, 0.1, 'ellipse', size=11, rotation=20, bbox={'boxstyle': 'ellipse,pad=0.2', 'fc': 'C2', 'ec': 'k', 'alpha': 0.4})
fig.text(0.1, 0.32, 'larrow', size=12, rotation=0, bbox={'boxstyle': 'larrow', 'fc': 'C3', 'ec': 'k', 'alpha': 0.4})
fig.text(0.4, 0.32, 'rarrow', size=13, rotation=10, bbox={'boxstyle': 'rarrow,pad=0.4', 'fc': 'C4', 'ec': 'k', 'alpha': 0.4})
fig.text(0.7, 0.32, 'darrow', size=14, rotation=20, bbox={'boxstyle': 'darrow', 'fc': 'C5', 'ec': 'k', 'alpha': 0.4})
fig.text(0.1, 0.54, 'round', size=15, rotation=0, bbox={'boxstyle': 'round,pad=0.3,rounding_size=0.8', 'fc': 'C6', 'ec': 'k', 'alpha': 0.4})
fig.text(0.4, 0.54, 'round4', size=16, rotation=10, bbox={'boxstyle': 'round4', 'fc': 'C7', 'ec': 'k', 'alpha': 0.4})
fig.text(0.7, 0.54, 'sawtooth', size=17, rotation=20, bbox={'boxstyle': 'sawtooth,tooth_size=0.4', 'fc': 'C8', 'ec': 'k', 'alpha': 0.4})
fig.text(0.1, 0.76, 'roundtooth', size=18, rotation=0, bbox={'boxstyle': 'roundtooth,pad=0.5', 'fc': 'C9', 'ec': 'k', 'alpha': 0.4})
fig.text(0.4, 0.76, 'round', size=19, rotation=10, bbox={'boxstyle': 'round,rounding_size=0.2', 'fc': 'C0', 'ec': 'k', 'alpha': 0.4})
fig.text(0.7, 0.76, 'larrow', size=20, rotation=20, bbox={'boxstyle': 'larrow,pad=0.1', 'fc': 'C1', 'ec': 'k', 'alpha': 0.4})
bs = mpatches.BoxStyle('Round', pad=0.6)
fig.text(0.75, 0.9, 'object', bbox={'boxstyle': bs, 'fc': 'w', 'ls': '--', 'lw': 2, 'hatch': '//', 'mutation_aspect': 0.5})
fig.text(0.4, 0.95, 'pad', bbox={'pad': 9, 'fc': 'none'})

if __name__ == "__main__":
    plt.show()
