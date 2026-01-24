func f(x: Int) -> Int {
    let a = 23
    func g(y: Int) -> Int {
        return y * y + a
    }
    return g(y: x + 5)
}

print(f(x: 7))
print(g(y: 5)) // error!

