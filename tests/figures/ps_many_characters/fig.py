# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
ax.text(0.02, 0.05, 'ĀāĂăĄąĆćĈĉĊċČčĎďĐđĒēĔĕĖėĘęĚěĜĝĞğ', fontsize=8)
ax.text(0.02, 0.15000000000000002, 'ĠġĢģĤĥĦħĨĩĪīĬĭĮįİıĲĳĴĵĶķĸĹĺĻļĽľĿ', fontsize=8)
ax.text(0.02, 0.25, 'ŀŁłŃńŅņŇňŉŊŋŌōŎŏŐőŒœŔŕŖŗŘřŚśŜŝŞş', fontsize=8)
ax.text(0.02, 0.35000000000000003, 'ŠšŢţŤťŦŧŨũŪūŬŭŮůŰűŲųŴŵŶŷŸŹźŻżŽžΑ', fontsize=8)
ax.text(0.02, 0.45, 'ΒΓΔΕΖΗΘΙΚΛΜΝΞΟΠΡΣΤΥΦΧΨΩΪΫάέήίΰαβ', fontsize=8)
ax.text(0.02, 0.55, 'γδεζηθικλμνξοπρςστυφχψωАБВГДЕЖЗИ', fontsize=8)
ax.text(0.02, 0.6500000000000001, 'ЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдежзи', fontsize=8)
ax.text(0.02, 0.7500000000000001, 'йклмнопрстуфхцчшщъыьэюя∀∁∂∃∄∅∆∇∈', fontsize=8)
ax.text(0.02, 0.8500000000000001, '∉∊∋∌∍∎∏∐∑−∓∔∕∖∗∘∙√∛∜∝∞∟∠∡∢∣∤∥∦∧∨', fontsize=8)
ax.text(0.02, 0.9500000000000001, '∩∪∫∬∭∮∯∰∱∲∳∴∵∶∷∸∹∺∻∼∽∾∿', fontsize=8)
ax.text(0.5, 0.97, 'fi ffl AV āЖ', fontsize=8, ha='center', rotation=3)

if __name__ == "__main__":
    plt.show()
