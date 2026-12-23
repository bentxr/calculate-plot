# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(4.0, 3.0))
fig.text(0.05, 0.8, '$\\alpha_i^2 + \\frac{x}{y}$')
fig.text(0.05, 0.5, 'mixed $\\sqrt{x+1}$ text', rotation=45, color='C1')
fig.text(0.5, 0.8, '$\\int_0^\\infty e^{-x} dx$', math_fontfamily='cm', size=16)
fig.text(0.5, 0.5, '$\\mathcal{L} \\hat{\\beta} \\mathbb{R}$', math_fontfamily='stix')
fig.text(0.5, 0.2, 'plain alpha a x')

if __name__ == "__main__":
    plt.show()
