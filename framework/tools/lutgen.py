#!/usr/local/bin/python 

import sys 
from math import * 

### useful functions ### 
def log2(x): 
    return log(x) / log(2) 
def sign(x): 
    if x < 0: 
        return -1 
    else: 
        return 1 

###  main ### 
if len(sys.argv) < 5: 
	print "lutgen - the easy way to generate C lookup tables" 
	print "" 
	print "Usage: lutgen [switches] <function> <start> <end> <values per row>" 
	print "" 
	print "Switches:" 
	print "  --hex              values are printed in hexadecimal" 
	print "  --cols             order values in columns. whitespaces or zeros are inserted" 
	print "                     depending on radix (hex, dec)" 
	print "  --min-col-width=n  set the minimum column width [default: 0]" 
	print "  --step=n           specifies the step size for loop variable 'i'" 
	print "                     [default: 1/-1]"
	print ""
	print "  <function>:        a mathmatical expression with input variable 'i' (in python code)" 
	print "  <start>:           start value of loop variable 'i' (can be an exression)" 
	print "  <end>:             end value of loop variable 'i' (can be an expression)" 
	print "  <values per row>   the number of values printed in a row" 
	print "                     (number of  colums)" 
	print "" 
	print "Example: lutgen \"int(0x10000*sin(2*3.1415*i/256))\" 0 255 8 --cols"
	print ""
	sys.exit(2) 

# initialize 
flag_hex    = False 
flag_cols   = False 
colwidth    = 0 
start       = int(eval(sys.argv[2])) 
end         = int(eval(sys.argv[3])) 
numcols     = int(sys.argv[4]) 
values      = [] 

# choose a default step size 
if start < end: 
    step = 1 
else: 
    step = -1 

# switches 
for i in sys.argv: 
    if i == "--hex": 
        flag_hex = True 
    if i == "--cols":    
        flag_cols = True 
    if i[:7] == "--step=": 
        step = int(i[7:]) 
    if i[:16] == "--min-col-width=": 
        colwidth = int(i[16:]) 

# evaluate values 
for i in range(start, end + sign(step), step): 
    value = eval(sys.argv[1]) 
 
    if flag_hex: 
        value = str(hex(value)).upper() 
        value = value.replace("0X", "0x") 
    else: 
        value = str(value) 

    values.append(value) 

    # extend column width if necessary 
    if len(value) > colwidth: 
        colwidth = len(value) 

# print table 
i = 0 
for entry in values: 
    if flag_cols: 
        for j in range(len(entry), colwidth): 
            if flag_hex: 
                entry = entry.replace("0x", "0x0") 
            else: 
                entry = " " + entry 

    if i < len(values)-1: 
        entry = entry + "," 

    sys.stdout.write(entry) 
    i = i + 1 

    # print new line if necessary 
    if i%numcols == 0: 
        print "" 


if i % numcols > 0:
    print ""