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


def fitted(x, y, degree):
    """Points of the polynomial that fits x and y best, by least squares, where both are numbers."""
    x, y = np.asarray(x, dtype=float), np.asarray(y, dtype=float)
    used = np.isfinite(x) & np.isfinite(y)
    places = np.linspace(x[used].min(), x[used].max(), 200)
    return places, np.polyval(np.polyfit(x[used], y[used], degree), places)


stars = read_table('stars.csv')
ra = np.array(stars['ra'], dtype=float)
n = np.array([value or '0' for value in stars['n']], dtype=np.int64)
n_missing = np.array([value == '' for value in stars['n']], dtype=np.bool)
x_fit, y_fit = fitted(ra, np.where(n_missing, np.nan, n), 1)
flux = np.array([value or 'nan' for value in stars['flux']], dtype=float)
line_x_fit, line_y_fit = fitted(ra[(n > 1) & ~n_missing], np.log10(flux)[(n > 1) & ~n_missing], 2)
line_x_fit_2, line_y_fit_2 = fitted([1.5, 3, 4, None, 6], [1, 1.5, 0.5, 3, 2], 3)

fig, ax = plt.subplots()
ax.scatter(ra, np.where(n_missing, np.nan, n))
ax.plot(x_fit, y_fit)
ax.plot(line_x_fit, line_y_fit, linestyle='--')
ax.plot(line_x_fit_2, line_y_fit_2)

if __name__ == "__main__":
    plt.show()
