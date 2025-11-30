import serial as ser
import numpy as np

s = ser.Serial()              # create an instance of ser
s.baudrate = 115200           # set baud rate
s.port = 'COM9'               # set com port
s.open()                      # open UART serial connection

nn = input('Enter number of bytes to read from UART: ')
n = int(nn)                   # number of bytes to read
data = s.read(n)              # read bytes

data_array = np.array(float(data[0]))   # initiate numpy array
i = 1
while i < n:
    data_array = np.append(data_array, float(data[i]))   # append to numpy array
    i = i + 1

print(data_array)

file = open("int_data", "wb")       # open a file in write mode
np.save(file, data_array)           # save numpy array to file
file.close
