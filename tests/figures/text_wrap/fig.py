# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(5, 4))
ax = fig.add_axes([0.2, 0.2, 0.6, 0.5])
ax.text(0.4, 0.1, "This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", ha='left', rotation=15, wrap=True)
ax.text(0.6, 0.5, "This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", ha='left', rotation=-15, wrap=True, color='r')
ax.text(0.5, 0.5, "This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", ha='right', rotation=-105, wrap=True, color='g')
ax.text(0.5, 0.9, "This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", fontsize=12, style='oblique', ha='center', va='top', wrap=True, bbox={'boxstyle': 'round', 'fc': 'w', 'alpha': 0.5})
ax.text(0.1, 0.3, "two\nThis is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True, ma='center', rotation=200, color='b')
ax.set_title("A title that is This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True)
fig.suptitle("The suptitle says: This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True, fontsize=9)
ax.set_xlabel("The  label  This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", wrap=True)
ax.annotate("An annotation This is a really long string that I'd rather have wrapped so that it doesn't go outside of the figure", (0.5, 0.5), xytext=(30, -20), textcoords='offset points', wrap=True, arrowprops={'arrowstyle': '->'}, size=7)

if __name__ == "__main__":
    plt.show()
