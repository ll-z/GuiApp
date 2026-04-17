#pragma once

#include <iosfwd>

/// 3 + 4 经 VM 相加并 native 打印；用于验证字节码管线已链接。
void igle_vm_self_test(std::ostream& log);
