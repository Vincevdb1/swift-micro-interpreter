func factorial(n: Int) -> Int {
    if n <= 0 {
        return 1
    } else {
        return n * factorial(n: n-1)
    }
}

print(factorial(n: 5))
