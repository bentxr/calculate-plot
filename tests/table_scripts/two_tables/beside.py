# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import csv
import locale
import pathlib

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")


def read_table(file_name):
    """The columns of a CSV file beside this script, by their names, as lists of texts."""
    with open(pathlib.Path(__file__).with_name(file_name), encoding="utf-8", newline="") as file:
        names, *rows = csv.reader(file)
    return {name: [row[i] for row in rows] for i, name in enumerate(names)}


first_table = read_table('first_table.csv')
x = np.array(first_table['x'], dtype=np.int64)
second = read_table('second.csv')
second_x = np.array(second['x'], dtype=np.int64)
second_fig = np.array(second['fig'], dtype=np.int64)

fig, ax = plt.subplots()
ax.boxplot([x, second_x, second_fig])
ax.plot(np.arcsin(np.sin(second_x)))

if __name__ == "__main__":
    plt.show()
