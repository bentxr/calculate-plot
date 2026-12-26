# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(8, 6), layout='constrained')
gs = fig.add_gridspec(2, 3)
a = fig.add_subfigure(gs[0], facecolor='pink')
b = fig.add_subfigure(gs[1, 0:2])
c = fig.add_subfigure(gs[:, 2], facecolor='0.9')
p = a.subplots(2, 2)
p[0, 0].set_ylabel('label')
q = b.add_subplot()
q.set_title('a title')
c.supxlabel('x')
c.subplots(3, 1)
z = fig.add_subplot(gs[0, 1])
z.set_ylabel('own')

if __name__ == "__main__":
    plt.show()
