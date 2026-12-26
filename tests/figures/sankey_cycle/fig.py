# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import sankey

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(8, 9))
s = sankey.Sankey(ax=ax, format='%.3G', unit=' MW', gap=0.5, scale=0.003839788658032262, shoulder=0.05, margin=0.2)
s.add(patchlabel='\n\nPump 1', rotation=90, facecolor='#37c959', flows=[35.0915, 0.01787, -35.10937], labels=['Shaft power', '', 'Main feedwater'], pathlengths=[0.4, 0.883, 0.25], orientations=[1, -1, 0])
s.add(patchlabel='heater', facecolor='#37c959', labels=['', '', 'Main'], flows=[35.10937, 45.10937, -80.21874], pathlengths=[0.25, 1.543, 0.25], orientations=[0, 1, 0], prior=0, connect=(2, 0))
s.add(patchlabel='Boiler', trunklength=1.6, flows=[80.21874, 20, -60, -40.21874], orientations=[0, -1, 1, -1], prior=1, connect=(2, 0), fc='none', ec='b', lw=2, alpha=0.5, labels='same')
s.finish()

if __name__ == "__main__":
    plt.show()
