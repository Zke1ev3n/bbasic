## TODO
- [x] complete expression bnf
- [x] bnf用右递归定义，parser用递归下降。但考虑算符运算符左结合的问题
- [x] 支持单行多语句
- [x] 支持PRINT多条数据
- [x] 完善数据类型，支持INT,FLOAT,STRING
- [x] 支持数组
- [x] 全局变量管理
- [x] 支持全局变量声明和赋值的代码生成
- [x] 编译时类型推导
- [x] 不同类型计算转换
- [x] 代码生成阶段不报错，统一在parser阶段报错
- [x] 符号和变量类代码优化
- [x] 汇编代码生成优化，添加注释等信息。在AST的visit方法中
- [x] 支持函数代码生成
- [x] 支持函数调用/局部变量等
- [ ] BBasic编译器编译出来会多一段数据重定位的初始化代码, 是DATA/READ语句的
- [x] 优化parser阶段的报错信息，比例类型不匹配阶段
- [x] 支持常量
- [x] 支持输入语句
- [x] 输入语句的类型转换
- [x] 支持While语句
- [x] 支持文件操作语句：OPEN/CLOSE/PUT/GET
- [ ] 拆分compiler和linker命令
- [ ] 实现反汇编器
- [x] 支持未声明变量（仅支持赋值语句）
- [x] 实现bbasic版本的FlappyBird
- [ ] 优化bbasic.bnf定义
- [x] 分析如果AST Line对象中的line_number_没有在构造函数中初始化时，解析FUNCTION的linenumber_会出现随机值。
- [x] 优化作用域和函数变量管理
- [x] 修复函数名和对应变量名都在一个scope下
- [x] 关键字不区分大小写
- [ ] 释放字符串句柄，特别是在做字符串栈计算时
- [x] 支持SHARED变量声明
- [x] 支持内联汇编
- [x] 支持链接标准库
- [x] 添加标准库代码后行号不对
- [ ] 添加更多命令行参数
- [ ] 修复BBVM负整数转float时的BUG
- [x] RET语句有BUG，分析如何处理栈帧

## 统计代码行数
```sh
find src/ -name "*.cc" -o -name "*.h" | xargs wc -l
```

## 表达式解析

A=B+C
栈的解析方法：
解析A，得到A在变量表中的索引
解析表达式B+C，方式是转成后缀表达式BC+
然后通过栈生成汇编
```
;表达式
push b
push c
pop r1
pop r0
cal int add r0, r1
push r0
pop r3
;保存结果
ld int [r0], r3
```

如果是用语法树
语法树的结构如下
```
assign
target A
operator +
left B
right C
```
遍历语法树，对于二元操作符
首先将左边表达式压栈
再将右边表达式压栈


对于数组的处理有一些区别
有两种情况，如果数组在左边
A(10, 10) = B + C
那么解析左值的时候，会将每一个下标当作表达式
最后结果类似如下
```
push 10
pop r3
push r3
push 10
pop r3
push r3
```
如果数组在右值，每个下标会按表达式解析，但不刷新栈，栈是右边全部表达式一起刷新
B = A(10, 10)
结果类似如下
```
;<Epression>
; Flush stack: 1 1 16  [3]
PUSH 10
PUSH 10
POP r3
POP r0
CAL int MUL r0,10
CAL int ADD r3,r0
CMP dword r3,100
JPC B LABEL3
LD int r3,99
LABEL3:
LD int r0,VINT_A
CAL int MUL r3,4
CAL int ADD r0,r3
PUSH [r0]
POP r3
;</Epression>
```

如果按照语法树
```
assign target B
variable A[literal 10, literal 10]
```
解析右边的表达式，得到A变量
```
push 10
push 10


## 类型推导
当我们使用PRINT语句打印字符串时
```
PRINT "B= ";
```
vmbasic在解析表示式时如果遇到字符串，首先会将字符串注册到全局变量中
然后会在栈中防止两个值
```
ES_OPERATOR->'c'
ES_VARINT->sid ; sid是字符串的索引
```
当解析到ES_VARINT时，会将字符串变量压栈
当解析到ES_OPERATOR并且值为c时，生成如下字符串，并将临时的栈类型更新为ES_VARSTRING
```
Output<<"POP r2\n";
Output<<"IN r3,2\n";
Output<<"IN r2,5\n";
Output<<"PUSH r3\n";
```
这一整段相当于在字符串管理器中创建一个新的字符串，并将解析到的字符串变量拷贝到这个地方，最后结果放在r3中。
得到如下表达式
```
;<Epression>
; Flush stack: 16 C  [2]
PUSH [CSTRING_4]
POP r2
IN r3,2
IN r2,5
PUSH r3
POP r3
;</Epression>
```
此时栈的类型为ES_VARSTRING，在Print解析函数中，会根据这个返回值来生成不同的汇编。


目前语法树解析并没有临时类型。
涉及使用类型推导结果的地方有：
- 表达式解析过程中存储临时类型用于生成不同汇编语句
- Print语句用来根据不同返回值类型生成不同的汇编语句
- IF语句用来判断表达式结果类型是否正确
- While语句用来判断表达式结果类型是否正确
- 函数调用时判断表达式结果类型是否和参数类型匹配
- 表达式解析过程中判断数组下标是否是INT类型
- 赋值语句判断表达式是否有返回类型
- 获取地址语句

vmbasic的类型信息主要有两种。一种是符号类型，这个主要是在表达式解析过程中生成计算栈时
```
enum { ID_OPERATOR=0,ID_INTEGER=1,ID_FLOAT=2,ID_STRING=3,ID_VAR=4,
		   ID_ARRAY=5,ID_FUN=6 };
```
另一种类型时栈类型，
```
enum {	ES_OPERATOR=0,ES_IMMINT=1,ES_IMMFLOAT=2,ES_CSTRING=3,	// 栈的类型
			ES_VARINT=0x10,ES_VARFLOAT=0x11,ES_VARSTRING=0x12,		// 全局变量
			ES_PTRINT=0x20,ES_PTRFLOAT=0x21,ES_PTRSTRING=0x22 };	// 指针变量
```


vmbasic在做类型推导时仍然是用的栈的方式，比如当解析如下表达式时
```
A%+1.0
```
首先解析表达式存放在input数组中, input中的值低位(0x100前)直接保存运算符的值，高位保存符号的索引。比如下面这里0x100保存的是变量A的符号索引0，0x101保存的是1.0的符号索引1。
```
0x100 + 0x101
```
然后会将表达式转成后缀形式存放在behind数组中。并解析behind数组，生成运算栈。如下的后缀表达式
```
0x100 0x101 +
```
这里有一个关键的栈结构体
```
struct EStack {
		long type;		// 类型见下面enum里面的定义
		long v;			// 如果类型是运算符，则为ASCII码
		char *name;		// 字符串指向变量本身
		char mode;      // 模式0变量1数组2函数
		char set;		// 0为全局变量，1为局部变量
		long behind;    // 后续的栈有多少个？ 
	};
```
上面的后缀表达式转成

```
EStack{ES_OPERATOR, '+', "", 0, 0, 0}
EStack{ES_IMMFLOAT, 1.0, "", 0, 0, 0}
EStack{ES_VARINT, index, "", 0, global, 0}
```
在做代码生成时（刷新运算栈），当读到运算符+，会获取临时栈中的两个值，并判断他们的类型。

在用语法树做解析时，当解析完成表达式后，需要推导当前表达式的类型
表达式返回的类型有
```
ES_VARSTRING
ES_IMMINT
ES_IMMFLOAT
```
当解析到栈中变量是ES_VARINT是，会将type设置成ES_IMMINT

## 类型转换
vmbasic支持不同类型的变量运算
比如对于
```
"123" + A%
```
会先将A%转成string

具体的
如果是int和float的运算，
- 算术运算和逻辑运算返回的类型都为float
- 关系运算返回的都是int
- 
如果是string和string/int/float的运算
- 如果是+运算，则返回string
- 如果是比较运算，包括=,>,>=,<,<=，返回int
- 其他运算非法（比如—）


## 字符串操作
首先当表达式解析遇到静态字符串时，会将这个字符串注册到字符串列表中。并在全局变量中添加一个ES_CSTRING的变量。
然后会在运算栈中添加这样两个
```
EStack{ES_OPERATOR, 'C', "", 0, 0, 0}
EStack{ES_VARINT, index, 'CSTRING_1', 0, 0, 0}
```
当刷新运算栈时，先获取到ES_VARINT，则将变量压栈。当获取到ESOPERATOR并且v='C'时，生成字符串引用代码并将结果压栈。

当表达式解析遇到字符串变量时，
```
EStack{ES_OPERATOR, 'C', "", 0, 0, 0}
EStack{ES_VARINT, index, 'VSTR_A', 0, 0, 0}
```

## 函数实现
在vmbasic中的IVMBetaScript中维护了一个function列表。
funcation的定义
```c
class Func
	{
	protected:
		int comp;
	public:
		Func() { comp=0; }
		int CompIt() { comp=1; return 0; }
		int Comped() { return comp; }
		iString name;	// 函数名字
		int type;		// INT/REAL/STRING
		IVMBetaVariable var;	// 函数用到的变量以及参数
		int parcount;			// 参数个数
		IVector<char> parlist;	// 参数种类
		Imstream code;				// 代码生成区
	};
```
Imstream保存了funcation的代码。
在IVMBetaScript中解析到函数时，会将当前的output输出流绑定到funcation的code。这样当写Output时不会在当前的流程中写入函数代码。
```
	Output.Bind(&FunPoint->code);	// 设置代码输出流
	Output<<"; This is a comment line\n";
	if (!ParseStatement()) return 0;
	Output.Bind(stream);			// 还原代码流
```
当主流程解析完后，会读取所有function，并生成函数代码。
```
	Output<<"\n;================ MAIN PROG ==================\n";
	if ((i=ParseStatement())<0) return 0;
	Output<<"EXIT\n";
	Output<<"\n;================ FUNCTIONS ==================\n";
	for (i=0;i<FunCount;i++) if (ExportFun(i)) return 0;
```

实现函数需要考虑关键的问题
### 栈帧
维护一个stackp栈顶指针，当



### 数组赋值
vmabasic中先将数组的index压栈
```
parseExpression() //index1
push r3
parseExpression() //index2
push r3
parseExpression() //pop r3
//加载变量地址到r0
pop r1,
pop r0
cal int mul r0, 10
...
//将r3中的值放在r0的地址中
ld int [r0], r3
```

新的实现
```
parseExpression() //pop r3
push r3 //存放表达式值
parseExpression() //index1
push r3
parseExpression() //index2
push r3
//加载变量地址到r0
pop r1
pop r0
cal int mul r0, 10
...
//加载表达式的值
pop r3
//赋值
ld int [r0], r3
```

## 编译工具流程
官方编译器中包含两个文件
- stdlib.lib： 标准库的代码文件
- stdlib.fls: 标准库的索引文件
有一个fls.exe工具，用于根据stdlib.lib生成stdlib.fls索引文件。

编译器在编译时会创建一个temp.bas，然后根据源码中用到的标准库函数从fls文件中找到对应的代码索引，然后将stdlib.lib对应的代码拷贝到temp.bas中。

编译器有几个参数
```
-r：未知
-nc: 不编译stdlib的常量
-opt：优化选项
-hr：应该也是跟编译优化相关
```

## ret语句
rs+=4
ld int rp, rs
