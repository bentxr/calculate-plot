# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
su = fig.suptitle('gone')
su.remove()
t = fig.text(0.5, 0.5, 'gone')
t.remove()
l = axs[0].plot([1, 2], label='a')
fl = fig.legend()
fl.remove()
l[0].set_color('r')
fig.suptitle('kept')
l1 = axs[0].legend()
l2 = axs[0].legend(loc='lower right')
l1.set_title('old')
l2.set_title('new')
b = axs[1].bar([1, 2], [3, 4], yerr=1, label='b')
b.remove()
b[0].set_color('r')
s = axs[1].stem([1, 2])
s.remove()
ti = axs[1].set_title('x')
axs[1].cla()
ti.set_text('none')
s.baseline.set_color('k')
axs[1].plot([1, 2], label='after')
axs[1].legend()

if __name__ == "__main__":
    plt.show()
