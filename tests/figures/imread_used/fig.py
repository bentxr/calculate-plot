# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale
from base64 import b64decode
from io import BytesIO

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(8, 3))
rgba = plt.imread(BytesIO(b64decode('iVBORw0KGgoAAAANSUhEUgAAAAwAAAAICAYAAADN5B7xAAABCklEQVR4nGNgUPXKn7LzHrOGb9H0PQ/ZtANKZ+1/wqkXXDH30HMew7DqBUdf8ZtE1i0+8VbIPKZx2WnG6N79H0+QAJiiM0qb+ues3Hb4wt1X31kE5bQtXIPicyrbJi9Yu+v4lYfvfnOIKunbeIYlF9R2TV+ycR/ztsf9ex48yy3+xdDOKyKlqK5nYu3ocS40+tGL/NI/TJ38YjKLNQ3MbJ29LoTHprwqLGcB2ZCSkrItJeVuirpJCsSGFDDYlZIimKJtAbUBKDA9JWUfw3HdyT/jj2pP/B57WLP/a/RB9d7PkftVuz+G71XufB+6W7H9bfBO+dbXgdtlm1/6b5VuZFSaylF9hgRAsqcBmMHPoPJy12sAAAAASUVORK5CYII=')), format='png')
grey = plt.imread(BytesIO(b64decode('iVBORw0KGgoAAAANSUhEUgAAAAwAAAAIEAAAAAC4H51uAAAAsElEQVR4nGNgYFBV9fLKz58yZefOe/dYmDU1/HyLi2ZMZ4yONgIDYyMYgLCYoqMzMspKm5v6++fMWbVy+7Yjhy9cuHf39Svm7dtu30pMTE/Pz/v6pbq6qZGDg59v2lQZaZbo6MjIqMjz5/r7oyK/fd22LSpSVubu3ahIhhPH9XWnTv79Myn+xFF97akTf39Pij1xWF+TUUWpuLikGARKUDDY8tLSpqYJYMu3QS1/9QoAa3tbfX5FsXsAAAAASUVORK5CYII=')))
fig.figimage(rgba, 20, 10)
axs[0].imshow(rgba)
axs[1].pcolormesh(grey)
axs[2].contourf(grey)

if __name__ == "__main__":
    plt.show()
