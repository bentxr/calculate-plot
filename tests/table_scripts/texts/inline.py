# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

odd_name = np.array([1, 2, 3, 4, 5, 6], dtype=np.int64)
ok = np.array([True, False, False, True, False, True], dtype=np.bool)
ok_missing = np.isin(np.arange(6), [2])
kind = np.array(['star', 'galaxy', 'star', '', 'star', 'quasar'], dtype=np.str_)
kind_missing = np.isin(np.arange(6), [3])

fig, ax = plt.subplots()
ax.pie(odd_name, labels=np.where(ok_missing | kind_missing, '', np.where(ok, kind + '!', kind)).tolist())

if __name__ == "__main__":
    plt.show()
