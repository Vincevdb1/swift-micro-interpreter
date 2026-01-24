func f() -> Bool {
    print(1)
    return true
}

print(false && f()) // f is not called
print(true || f()) // f is not called
print(true && f())
print(false || f())
