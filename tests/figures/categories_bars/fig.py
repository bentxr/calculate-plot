# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 3, figsize=(11, 6))
a[0, 0].bar(['apples', 'pears', 'plums'], [3, 1.5, 2], yerr=0.2, capsize=3, width=0.3)
a[0, 1].barh(['apples', 'pears', 'plums'], [3, 1.5, 2], height=0.7, xerr=[0.1, 0.2, 0.3])
a[0, 2].bar([1, 2, 3], ['lo', 'hi', 'mid'])
a[1, 0].bar('one', 3)
a[1, 0].bar(['two', 'three'], [1, 2], bottom=0.1, log=True)
a[1, 1].errorbar(['a', 'b', 'c'], [1, 2.5, 2], yerr=0.3, fmt='s-')
a[1, 1].stem(['b', 'c', 'e'], [1, 2, 1])
a[1, 2].errorbar([1, 2.5, 2], ['a', 'b', 'c'], xerr=[0.1, 0.2, 0.3], fmt='o', capsize=4)

if __name__ == "__main__":
    plt.show()
