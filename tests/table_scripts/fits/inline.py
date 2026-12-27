# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")


def fitted(x, y, degree):
    """Points of the polynomial that fits x and y best, by least squares, where both are numbers."""
    x, y = np.asarray(x, dtype=float), np.asarray(y, dtype=float)
    used = np.isfinite(x) & np.isfinite(y)
    places = np.linspace(x[used].min(), x[used].max(), 200)
    return places, np.polyval(np.polyfit(x[used], y[used], degree), places)


ra = np.array([1.5, 2.5, 3.5, 4.5, 5.5, 6.5], dtype=float)
n = np.array([1, 2, 0, 4, 5, 3], dtype=np.int64)
n_missing = np.isin(np.arange(6), [2])
x_fit, y_fit = fitted(ra, np.where(n_missing, np.nan, n), 1)
flux = np.array([10.0, 100.0, np.nan, 1000.0, np.nan, 40.0], dtype=float)
line_x_fit, line_y_fit = fitted(ra[(n > 1) & ~n_missing], np.log10(flux)[(n > 1) & ~n_missing], 2)
line_x_fit_2, line_y_fit_2 = fitted([1.5, 3, 4, None, 6], [1, 1.5, 0.5, 3, 2], 3)

fig, ax = plt.subplots()
ax.scatter(ra, np.where(n_missing, np.nan, n))
ax.plot(x_fit, y_fit)
ax.plot(line_x_fit, line_y_fit, linestyle='--')
ax.plot(line_x_fit_2, line_y_fit_2)

if __name__ == "__main__":
    plt.show()
