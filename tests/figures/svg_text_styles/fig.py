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
a.set_ylim(0, 12)
a.text(0.05, 0.3, 'bold & <tags>', weight='bold')
a.text(0.05, 1.3, 'weight 550', weight=550)
a.text(0.05, 2.3, 'semibold', weight='semibold')
a.text(0.05, 3.3, 'regular', weight='regular')
a.text(0.05, 4.3, 'italic', style='italic', color='C1')
a.text(0.05, 5.3, 'oblique mono', style='oblique', family='monospace')
a.text(0.05, 6.3, 'families é', family=["O'Neil Sans", 'sans', 'serif'])
a.text(0.05, 7.3, 'half seen', alpha=0.5, color='red')
a.text(0.05, 8.3, 'a colour with alpha', color=(0, 0, 1, 0.25))
a.text(0.05, 9.3, 'small caps', variant='small-caps', stretch='expanded', size='x-large')
a.text(0.05, 10.3, 'a link', clip_on=True)
a.text(0.05, 11.3, 'stretch 300', stretch=300, size=7.123456)

if __name__ == "__main__":
    plt.show()
