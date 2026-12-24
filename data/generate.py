import random

n = int(input())
s = f'{n}\n'
for i in range(n):
    for j in range(n + 1):
        s += str(random.randint(-1000, 1000)) + ' '
    s += '\n'

with open('data/generator.txt', 'w') as f:
    f.write(s)
