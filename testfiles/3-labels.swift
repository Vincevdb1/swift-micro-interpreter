func f(x: Int) -> Int {
    return x + 2
}

f(5) // error!
f(x: 5) // ok

func g(x: Int, y: Int) -> Int {
    return x + y
}

g(y: 3, x: 1) // error!
g(x: 1, y: 3) // ok
