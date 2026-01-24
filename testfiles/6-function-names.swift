func f(x: Int, y: Int) -> Int {
    return x + y
}

func f(x: Int, y: Bool) -> Int {
    return x
}

func f(a: Int, b: Int) -> Int {
    return a * b
}

func f(a: Int) -> Int {
    return a * 2
}

print(f(x: 3, y: 3)) // 6
print(f(x: 3, y: true)) // 3
print(f(a: 3, b: 3)) // 9
print(f(a: 4)) // 8
