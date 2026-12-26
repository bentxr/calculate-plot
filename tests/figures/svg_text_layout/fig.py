# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'svg.fonttype': 'none',
})
fig, a = plt.subplots(1, 1, figsize=(6, 5))
a.set_xlim(0, 5)
a.set_ylim(0, 5)
a.text(0.7, 0.7, 'left top', ha='left', va='top', rotation=0, rotation_mode='default')
a.text(1.7, 0.7, 'center top', ha='center', va='top', rotation=0, rotation_mode='default')
a.text(2.7, 0.7, 'right top', ha='right', va='top', rotation=0, rotation_mode='default')
a.text(0.7, 1.7, 'left center', ha='left', va='center', rotation=30, rotation_mode='anchor')
a.text(1.7, 1.7, 'center center', ha='center', va='center', rotation=30, rotation_mode='anchor')
a.text(2.7, 1.7, 'right center', ha='right', va='center', rotation=30, rotation_mode='anchor')
a.text(0.7, 2.7, 'left baseline', ha='left', va='baseline', rotation=30, rotation_mode='default')
a.text(1.7, 2.7, 'center baseline', ha='center', va='baseline', rotation=30, rotation_mode='default')
a.text(2.7, 2.7, 'right baseline', ha='right', va='baseline', rotation=30, rotation_mode='default')
a.text(0.7, 3.7, 'left bottom', ha='left', va='bottom', rotation=-90, rotation_mode='anchor')
a.text(1.7, 3.7, 'center bottom', ha='center', va='bottom', rotation=-90, rotation_mode='anchor')
a.text(2.7, 3.7, 'right bottom', ha='right', va='bottom', rotation=-90, rotation_mode='anchor')
a.text(3.5, 0.6, 'two\nlines, centred', ha='center', rotation=20)
a.text(3.5, 2.5, 'two\nlines', rotation=20, rotation_mode='anchor')
a.annotate('an arrow', (1, 4.5), xytext=(3, 4.7), arrowprops={'arrowstyle': '->'}, bbox={'boxstyle': 'round', 'fc': '0.9'})

if __name__ == "__main__":
    plt.show()
