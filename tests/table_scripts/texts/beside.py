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


stars = read_table('stars.csv')
odd_name = np.array(stars['odd name'], dtype=np.int64)
ok = np.array([value == 'True' for value in stars['ok']], dtype=np.bool)
ok_missing = np.array([value == '' for value in stars['ok']], dtype=np.bool)
kind = np.array(stars['kind'], dtype=np.str_)
kind_missing = np.array([value == '' for value in stars['kind']], dtype=np.bool)

fig, ax = plt.subplots()
ax.pie(odd_name, labels=np.where(ok_missing | kind_missing, '', np.where(ok, kind + '!', kind)).tolist())

if __name__ == "__main__":
    plt.show()
