let a = 5

func f() -> Int {
    print(a)
    return 5
}

if a < 10 {
    var a = 7
    f() // 5
}

print(a) // 5
