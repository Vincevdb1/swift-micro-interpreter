var x = 0;
func test(x: Int) -> Int {
    var y = x + 1
    if (y < 5) {
        print(true);
        y = test(x: y)
    }
    return y
}
print(test(x: x))
