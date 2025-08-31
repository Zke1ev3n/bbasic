## FLAPPYBIRD设计

## BBasic资源管理函数

1、LOADRES(FILE$,ID)

功能：从指定的rlb文件中载入图象资源。

语法：pic = LOADRES(资源库文件名,资源ID)

说明：资源库是由上面步骤生成的RLB文件，到具体的词典机型上时，可以使用由工具转换而成的lib文件。资源ID就是在工具界面中文件名前面的数字。例如这里的数字1就是bootpic.bmp的资源ID。

2、FREERES(PIC)

功能： 释放通过LOADRES函数载入的资源。

语法：FREERES(pic)

说明：pic就是通过LOADRES函数载入的资源。

3、GETPICWID(PIC)

    功能：获取指定资源的象素宽度

语法：GETPICWID(pic)

说明：pic就是通过LOADRES函数载入的资源。

4、GETPICHGT(PIC)

    功能：获取指定资源的象素高度

语法：GETPICHGT(pic)

说明：pic就是通过LOADRES函数载入的资源。


三、图形编程接口函数

1、CREATEPAGE()

功能：创建一个和屏幕兼容的页面

语法：page = CREATEPAGE()

说明：page为一个整型变量。用来存放返回的页面。

2、DELETEPAGE(PAGE)

功能：删除指定的页面

语法：DELETEPAGE(page)

说明：page就是由CREATEPAGE函数创建的页面。

3、SHOWPIC(PAGE,PIC,DX,DY,W,H,X,Y,MODE)

功能：显示指定的图象资源到指定的页面。

语法：SHOWPIC(PAGE,PIC,DX,DY,W,H,X,Y,MODE)

说明：page就是由CREATEPAGE函数创建的页面。当page=-1时，图片将直接显示到前台屏幕上。

    pic是由LOADRES函数载入的资源。

    DX,DY是要把图片显示到的屏幕坐标。

    W,H是要显示的高度和宽度。

    X,Y是从图片中开始显示的坐标。

    MODE为显示模式，目前只支持1，为透明模式。若图片使用了关键颜色，则关键颜色就呈透明显示。关键颜色为RGB=255,0,255的紫色。

4、FLIPPAGE(PAGE)

功能：将页面中的内容映射到屏幕上。

语法：FLIPPAGE(page)

说明：幕后的屏幕内容要显示到前台屏幕上，必须通过这个函数来实现。

5、BITBLTPAGE(DEST,SRC)

功能：页面对拷。

语法：BITBLTPAGE(page1,page2)

说明：将page2中的内容显示映射到page1中。

6、STRETCHBLTPAGE(X,Y,DEST,SRC)

功能：页面对拷(增强)。

语法：STRETCHBLTPAGE(x,y,page1,page2)

说明：将page2中的内容显示映射到page1中。page2从0,0开始的位置映射，映射到page1中的位置由x,y给出。

7、FILLPAGE(PAGE,X,Y,WID,HGT,COLOR)

功能：用指定的颜色填充页面。

语法：FILLPAGE(PAGE,X,Y,WID,HGT,COLOR)

说明：page为指定的页面。当page=-1时，将直接填充前台屏幕。

      x,y,wid,hgt指定了填充的区域坐标和宽度高度。

      color为标准的24位RGB颜色值。

9、PIXEL(PAGE,X,Y,COLOR)

功能：像指定的页面画点。

语法：PIXEL(PAGE,X,Y,COLOR)

说明：page为指定的页面。当page=-1时，将直接画到前台屏幕上。

      x,y给出了点的屏幕象素坐标。

      color为标准的24位RGB颜色值。

10、READPIXEL(PAGE,X,Y)

功能：读取指定页面上一点的颜色值。

语法：color = READPIXEL(PAGE,X,Y)

说明：page为指定的页面。当page=-1时，将直接从前台屏幕上读取。

      x,y给出了点的屏幕象素坐标。

      返回的color为标准的24位RGB颜色值。

11、COLOR(FRONT,BACK,FRAME)

功能：设置屏幕上的字体颜色，字体背景颜色和边框颜色

语法：COLOR(FRONT,BACK,FRAME)

说明：由于这个函数是和print语句搭配使用的，而print只能将内容显示到前台屏幕上。所以这里没有page参数。

      front为要设置的字体颜色，值为标准的24位RGB颜色值。

      back为要设置的字体背景颜色，值为标准的24位RGB颜色值。

      frame为要设置的边框颜色，值为标准的24位RGB颜色值。由于目前每提供创建子窗口的window指令，所以这个参数并无实际意义。

12、FONT(F)

详见这里

13、SETBKMODE(mode)

功能：设置字体是否透明显示

语法：SETBKMODE(mode)

说明：mode的取值，可以为：TRANSPARENT或OPAQUE，这两个值在stdlib.lib文件中一定预定义好了。

      TRANSPARENT为透明显示，即字体的背景颜色无效。

      OPAQUE为不透明显示，即字体的背景颜色有效。

14、PIXLOCATE(LINE,ROW)

详见这里

15、SETPEN(PAGE,STYLE,WID,COLOR)

功能：设置画笔。

语法：SETPEN(页面,画笔样式,线宽,颜色)

说明：设置的画笔，是和PAGE关联的。就是说，对一个PAGE设置了一种画笔后，不会影响另一个PAGE的画笔。画笔被设置后，虽有绘图函数都将使用画笔的属性（颜色，线宽和样式）绘制边框线(直线是特殊的边框线)。目前画笔只支持PEN_SOLID(实线模式)，线宽只支持1。

16、SETBRUSH(PAGE,STYLE)

功能：设置画刷。

语法：SETBRUSH(页面，样式)

说明：画刷和画笔的作用机制类似。画刷影响的是对图形的填充样式。目前支持的样式只有BRUSH_SOLID(实心填充模式)

17、MOVETO(PAGE,X,Y)

功能：设置画线的起始点

格式：MOVETO(页面,X坐标,Y坐标)

说明：设置画线的起始点。当执行过画线函数后，该点将被自动更新为画线函数的终点。

18、LINETO(PAGE,X,Y)

功能：从起始点画线到目标点

格式：LINETO(页面,终点X坐标,终点Y坐标)

说明：画线的起始点是MOVETO函数设置的。执行本函数后，下次画线的起始点，将被更新成本函数中的坐标。

19、RECTANGLE(PAGE,LEFT,TOP,RIGHT,BOTTOM)

功能：画矩形

格式：RECTANGLE(页面,LEFT,TOP,RIGHT,BOTTOM)

说明：没什么好说的^_^。页面后面的4个参数是矩形的左，上，右，下的坐标值。

20、CIRCLE(PAGE,CX,CY,CR)

功能：画圆

格式：CIRCLE(页面,圆心X坐标,圆心Y坐标,半径)

说明：也没什么好说的。^_^


## 资源描述
图片资源存放在flappybird.lib中。可以通过如下语句获取。
LOADRES("flappybird.lib", index)

其中每个index对应的图片
- 1: 数字0，用于显示分数
- 2: 数字1，用于显示分数
- 3: 数字2，用于显示分数
- 4: 数字3，用于显示分数
- 5: 数字4, 用于显示分数
- 6: 数字5，用于显示分数
- 7: 数字6，用于显示分数
- 8: 数字7，用于显示分数
- 9: 数字8，用于显示分数
- 10: 数字9，用于显示分数
- 11：白天的背景
- 12：黑夜的背景
- 13：底部显示的地面
- 14：蓝色的鸟向下状态
- 15：蓝色的鸟平衡状态
- 16：蓝色的鸟向上状态
- 17：游戏结束标语
- 18：游戏开始提示
- 19：绿色管道
- 20：红色管道
- 21：红色的鸟向下状态
- 22：红色的鸟平衡状态
- 23：红色的鸟向上状态
- 24：黄色的鸟向下状态
- 25：黄色的鸟平衡状态
- 26：黄色的鸟向上状态


