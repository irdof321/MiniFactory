class Test
{
public:
    int getValue() const
    {
        return 42;
    }
};

extern "C" int TestCpp()
{
    Test test;
    return test.getValue();
}