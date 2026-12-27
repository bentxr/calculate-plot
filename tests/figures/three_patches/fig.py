# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import matplotlib.patches as mpatches
from mpl_toolkits.mplot3d import art3d

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[9, 6])
c1 = mpatches.Circle([0.5, 0.5], 0.3, color='g')
r1 = mpatches.Rectangle([0.1, 0.2], 0.5, 0.6, angle=20, facecolor='r', alpha=0.5)
e1 = mpatches.Ellipse([0.5, 0.5], 0.8, 0.3, fill=False)
p1 = mpatches.Polygon([[0, 0], [1, 0.2], [0.4, 0.9]], hatch='x', facecolor='c')
k0 = mcoll.PolyCollection([[[0.4152, 0.0353], [0.0028, 0.5354], [0.0506, 0.0927]], [[0.1088, 0.4541], [0.9927, 0.4851], [0.4586, 0.4365]], [[0.5011, 0.4471], [0.7262, 0.8979], [0.6979, 0.4233]]], facecolors=['r', 'g', 'b'], alpha=0.7)
k1 = mcoll.LineCollection([[[0.6495, 0.9095], [0.1536, 0.2373], [0.6191, 0.687], [0.6426, 0.5885]], [[0.8294, 0.4789], [0.8076, 0.9624], [0.4354, 0.8588], [0.7182, 0.8887]], [[0.0462, 0.9131], [0.7668, 0.9624]], [[0.9813, 0.2855], [0.67, 0.1413], [0.5951, 0.9196]]], colors=['r', 'g'])
k2 = mcoll.PolyCollection([[[0.192, 0.3499], [0.0797, 0.1947], [0.2077, 0.096]], [[0.9997, 0.8875], [0.4638, 0.7437], [0.6952, 0.5225]], [[0.4235, 0.6641], [0.5555, 0.2659], [0.3643, 0.6273]]], facecolors='y', edgecolors='k')
k3 = mcoll.PolyCollection([[[0.6271, 0.2096], [0.6098, 0.8749], [0.8713, 0.6523], [0.0702, 0.4235]]], facecolors='m')
k4 = mcoll.LineCollection([[[0.089, 0.0552], [0.2547, 0.4569], [0.7594, 0.6288]], [[0.2825, 0.6951], [0.5065, 0.5075], [0.2636, 0.4416]]])
a0 = fig.add_subplot(2, 3, 1, projection='3d')
a0.add_patch(c1)
a1 = fig.add_subplot(2, 3, 2, projection='3d')
a1.add_patch(r1)
a1.add_patch(e1)
a2 = fig.add_subplot(2, 3, 3, projection='3d')
a2.add_patch(p1)
a2.plot([0, 1], [0, 1], [0, 1])
a3 = fig.add_subplot(2, 3, 4, projection='3d')
a3.add_collection3d(k0, zs=[0.1, 0.5, 0.9], zdir='y')
a3.add_collection3d(k1, zs=[0.2, 0.4, 0.6, 0.8], zdir='x')
a4 = fig.add_subplot(2, 3, 5, projection='3d')
a4.add_collection3d(k2, zs=0.5, zdir='-x')
a4.set_proj_type('ortho')
a5 = fig.add_subplot(2, 3, 6, projection='3d')
a5.add_collection3d(k3, autolim=False)
a5.add_collection3d(k4, zs=0.3)
art3d.pathpatch_2d_to_3d(c1, z=0, zdir='x')
art3d.patch_2d_to_3d(r1, z=0.4, zdir='y')
art3d.pathpatch_2d_to_3d(e1, 0.7, 'z')
art3d.pathpatch_2d_to_3d(p1, z=1, zdir='y')

if __name__ == "__main__":
    plt.show()
