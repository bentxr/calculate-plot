# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'svg.fonttype': 'none',
})
fig, a = plt.subplots(1, 1, figsize=(6, 5))
a.set_title('Text and $\\alpha^2$', color='navy')
a.text(0.05, 0.06, '$\\frac{a+b}{\\sqrt{c}}$ words')
a.text(0.05, 0.19, '$\\mathrm{rm}\\ \\mathit{it}\\ \\mathbf{bf}\\ \\mathtt{tt}\\ \\mathcal{C}\\ \\mathbb{R}$', size=14)
a.text(0.05, 0.32, '$\\sum_{i=0}^\\infty x_i$', rotation=30, color='green', alpha=0.5)
a.text(0.05, 0.45, '$\\beta$', math_fontfamily='cm')
a.text(0.05, 0.5800000000000001, '$\\int_0^1 f(x)\\,dx = \\leq$', math_fontfamily='stix')
a.text(0.05, 0.71, '$x < y > z$ $\\overline{ab}$', math_fontfamily='stixsans')
a.text(0.05, 0.8400000000000001, 'price \\$5')

if __name__ == "__main__":
    plt.show()
