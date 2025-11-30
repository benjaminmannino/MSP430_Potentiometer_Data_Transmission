import numpy as np
import matplotlib.pyplot as plt

file = open("int_data", "rb")           # open file in read binary mode
data_array = np.load(file)              # read file to numpy array
file.close()

n = len(data_array)
m = max(data_array)


scaled_x = np.linspace(0,15,285)

scaled_y = -135 + (data_array * (270 / 255))

fig, ax = plt.subplots()                # create a figure containing a single axes
ax.plot(scaled_x, scaled_y)                     # plot data_array
ax.set(xlim=(0, 15), xticks=np.arange(0, 16, 1),  # set axes limits & ticks
       ylim=(-145, 145), yticks=np.arange(-145, 146, 10))
ax.set(xlabel='time (s)', ylabel='angle') # add labels
ax.grid()
plt.show()                              # show the figure
