' Flappy Bird Game for BBasic
' 游戏常量定义
CONST SCREEN_WIDTH = 240
CONST SCREEN_HEIGHT = 320
CONST GROUND_SPEED = 2
CONST PIPE_SPEED = 2
CONST PIPE_GAP = 100    ' 管道间距
CONST PIPE_SPAWN_INTERVAL = 80  ' 生成间隔帧数
CONST GRAVITY = 0.4    ' 重力加速度
CONST JUMP_SPEED = -8.0  ' 跳跃初速度
CONST MAX_SPEED = 8.0   ' 最大下落速度
CONST BIRD_WIDTH = 34   ' 小鸟宽度
CONST BIRD_HEIGHT = 24  ' 小鸟高度
CONST PIPE_WIDTH = 52   ' 管道宽度

' 全局变量
DIM g_Background
DIM g_BackgroundDay
DIM g_BackgroundNight
DIM g_GroundPic
DIM g_GroundX
DIM page
DIM g_PipePicDown  ' 19号资源
DIM g_PipePicUp    ' 20号资源
DIM g_Pipes%(10,2) ' x, gapY
DIM g_CurrentPipeCount
DIM g_LastPipeSpawn
DIM TIMER
DIM g_GameOver      ' 游戏结束标志
DIM g_GameStart     ' 游戏开始标志
DIM g_Score         ' 当前分数
DIM g_NumberPics(9) ' 数字图片资源 (0-9)
DIM g_GameOverPic   ' 游戏结束标语
DIM g_GameStartPic  ' 游戏开始提示

' 小鸟相关变量
DIM g_BirdPicUp    ' 小鸟向上飞的图片
DIM g_BirdPicDown  ' 小鸟向下飞的图片
DIM g_BirdX        ' 小鸟X坐标
DIM g_BirdY        ' 小鸟Y坐标
DIM g_BirdSpeed!   ' 小鸟速度
DIM g_isDown       ' 小鸟是否向下飞

' 检查碰撞
FUNCTION CheckCollision()
    DIM i, pipeX, pipeY, gapY
    DIM birdLeft, birdRight, birdTop, birdBottom
    
    ' 计算小鸟的碰撞盒
    birdLeft = g_BirdX - BIRD_WIDTH/2
    birdRight = g_BirdX + BIRD_WIDTH/2
    birdTop = g_BirdY - BIRD_HEIGHT/2
    birdBottom = g_BirdY + BIRD_HEIGHT/2
    
    ' 检查是否撞到地面
    IF birdBottom >= SCREEN_HEIGHT - 70 THEN
        CheckCollision = 1
        RETURN
    END IF
    
    ' 检查是否撞到天花板
    IF birdTop <= 0 THEN
        CheckCollision = 1
        RETURN
    END IF
    
    ' 检查是否撞到管道
    i = 0
    WHILE i < g_CurrentPipeCount
        pipeX = g_Pipes%(i,0)
        gapY = g_Pipes%(i,1)
        
        ' 检查是否与管道水平重叠
        IF birdRight > pipeX AND birdLeft < pipeX + PIPE_WIDTH THEN
            ' 检查是否与上管道碰撞
            IF birdTop < gapY THEN
                CheckCollision = 1
                RETURN
            END IF
            ' 检查是否与下管道碰撞
            IF birdBottom > gapY + PIPE_GAP THEN
                CheckCollision = 1
                RETURN
            END IF
        END IF
        i = i + 1
    WEND
    
    CheckCollision = 0
END FUNCTION

' 检查是否通过管道
FUNCTION CheckPassPipe()
    DIM i, pipeX
    i = 0
    WHILE i < g_CurrentPipeCount
        pipeX = g_Pipes%(i,0)
        ' 简化的检测逻辑：当管道右边缘经过小鸟位置时增加分数
        IF pipeX + PIPE_WIDTH < g_BirdX AND pipeX + PIPE_WIDTH + PIPE_SPEED >= g_BirdX THEN
            g_Score = g_Score + 1
        END IF
        i = i + 1
    WEND
END FUNCTION

' 生成新管道
FUNCTION SpawnPipe()
    IF g_CurrentPipeCount >= 10 THEN RETURN
    DIM gapY
    ' 调整随机范围，确保管道不会太靠近屏幕边缘
    gapY = RND(SCREEN_HEIGHT - PIPE_GAP - 160) + 80
    g_Pipes%(g_CurrentPipeCount,0) = SCREEN_WIDTH
    g_Pipes%(g_CurrentPipeCount,1) = gapY
    g_CurrentPipeCount = g_CurrentPipeCount + 1
END FUNCTION

' 初始化游戏
FUNCTION InitGame()
    g_BackgroundDay = LOADRES("flappybird.lib", 11)
    g_BackgroundNight = LOADRES("flappybird.lib", 12)
    g_GroundPic = LOADRES("flappybird.lib", 13)
    g_PipePicDown = LOADRES("flappybird.lib", 15)
    g_PipePicUp = LOADRES("flappybird.lib", 14)
    g_BirdPicDown = LOADRES("flappybird.lib", 18)   ' 加载小鸟向上飞的图片
    g_BirdPicUp = LOADRES("flappybird.lib", 19) ' 加载小鸟向下飞的图片
    g_GameOverPic = LOADRES("flappybird.lib", 17) ' 加载游戏结束标语
    g_GameStartPic = LOADRES("flappybird.lib", 16) ' 加载游戏开始提示
    
    ' 加载数字图片资源 (0-9)
    DIM i
    i = 0
    WHILE i <= 9
        g_NumberPics(i) = LOADRES("flappybird.lib", i+1)
        i = i + 1
    WEND
    
    page = CREATEPAGE()
    g_GroundX = 0
    g_CurrentPipeCount = 0
    g_LastPipeSpawn = 0
    TIMER = 0
    g_GameOver = 0
    g_GameStart = 0  ' 设置游戏开始状态
    g_isDown = 1
    g_Score = 0  ' 重置分数
    
    ' 初始化小鸟位置和速度
    g_BirdX = SCREEN_WIDTH / 3
    g_BirdY = SCREEN_HEIGHT / 2
    g_BirdSpeed! = 0  ' 设置初始下落速度
    
    RANDOMIZE(1)
    ' 随机选择背景
    IF RND(2) = 1 THEN
        g_Background = g_BackgroundDay
    ELSE
        g_Background = g_BackgroundNight
    END IF

    
    ' 立即生成第一个管道
    SpawnPipe()
END FUNCTION

' 更新管道位置
FUNCTION UpdatePipes()
    DIM i
    i = 0
    WHILE i < g_CurrentPipeCount
        g_Pipes%(i,0) = g_Pipes%(i,0) - PIPE_SPEED
        IF g_Pipes%(i,0) + GETPICWID(g_PipePicDown) < 0 THEN
            IF i < g_CurrentPipeCount - 1 THEN
                g_Pipes%(i,0) = g_Pipes%(g_CurrentPipeCount-1,0)
                g_Pipes%(i,1) = g_Pipes%(g_CurrentPipeCount-1,1)
            END IF
            g_CurrentPipeCount = g_CurrentPipeCount - 1
            i = i - 1
        END IF
        i = i + 1
    WEND
END FUNCTION

' 绘制管道
FUNCTION DrawPipes()
    DIM i, pipeH, pipeW
    pipeH = GETPICHGT(g_PipePicDown)
    pipeW = GETPICWID(g_PipePicDown)
    i = 0
    WHILE i < g_CurrentPipeCount
        ' 上管道（朝下，gapY-管道高度）
        SHOWPIC(page, g_PipePicUp, g_Pipes%(i,0), g_Pipes%(i,1) - pipeH, pipeW, pipeH, 0, 0, 1)
        ' 下管道（从gapY+PIPE_GAP开始）
        SHOWPIC(page, g_PipePicDown, g_Pipes%(i,0), g_Pipes%(i,1) + PIPE_GAP, pipeW, pipeH, 0, 0, 1)
        i = i + 1
    WEND
END FUNCTION

' 绘制游戏开始提示
FUNCTION DrawGameStart()
    DIM picW, picH
    picW = GETPICWID(g_GameStartPic)
    picH = GETPICHGT(g_GameStartPic)
    ' 在屏幕中央显示游戏开始提示
    SHOWPIC(page, g_GameStartPic, (SCREEN_WIDTH - picW) / 2, (SCREEN_HEIGHT - picH) / 2, picW, picH, 0, 0, 1)
END FUNCTION

' 更新小鸟位置
FUNCTION UpdateBird()
    ' 如果游戏结束，不再更新小鸟位置
    IF g_GameOver THEN RETURN
    
    ' 检查是否按空格键
    IF KEYPRESS(32) THEN  ' 空格键的ASCII码是32
        ' 如果游戏未开始，开始游戏
        IF g_GameStart = 0 THEN
            g_GameStart = 1
            RETURN
        END IF
        ' 游戏进行中，执行跳跃
        g_isDown = 0
        g_BirdSpeed! = JUMP_SPEED
    END IF
    
    ' 如果游戏未开始，不更新位置
    IF g_GameStart = 0 THEN RETURN
    
    IF g_isDown = 1 THEN
        g_BirdSpeed! = g_BirdSpeed! + GRAVITY
        ' 限制最大下落速度
        IF g_BirdSpeed! > MAX_SPEED THEN
            g_BirdSpeed! = MAX_SPEED
        END IF
    ELSE
        g_BirdSpeed! = g_BirdSpeed! + 0.7
        if g_BirdSpeed! >= 0 THEN
            g_BirdSpeed! = 0
            g_isDown = 1
        END IF
    END IF
    
    ' 更新位置
    g_BirdY = g_BirdY + g_BirdSpeed!
    
    ' 检查是否通过管道
    CheckPassPipe()
    
    ' 检查碰撞
    IF CheckCollision() = 1 THEN
        g_GameOver = 1
    END IF
END FUNCTION

' 绘制小鸟
FUNCTION DrawBird()
    DIM birdW, birdH
    IF g_BirdSpeed! < 0 THEN
        ' 上升时使用向上飞的图片
        birdW = GETPICWID(g_BirdPicUp)
        birdH = GETPICHGT(g_BirdPicUp)
        SHOWPIC(page, g_BirdPicUp, g_BirdX - birdW/2, g_BirdY - birdH/2, birdW, birdH, 0, 0, 1)
    ELSE
        ' 下落时使用向下飞的图片
        birdW = GETPICWID(g_BirdPicDown)
        birdH = GETPICHGT(g_BirdPicDown)
        SHOWPIC(page, g_BirdPicDown, g_BirdX - birdW/2, g_BirdY - birdH/2, birdW, birdH, 0, 0, 1)
    END IF
END FUNCTION

' 绘制分数
FUNCTION DrawScore()
    DIM scoreStr$, i, digit, x, totalWidth
    scoreStr$ = STR$(g_Score)
    ' 计算总宽度以居中显示
    totalWidth = LEN(scoreStr$) * 20
    x = (SCREEN_WIDTH - totalWidth) / 2
    
    ' 绘制每个数字
    i = 0
    WHILE i < LEN(scoreStr$)
        digit = VAL(MID$(scoreStr$, i, 1))
        SHOWPIC(page, g_NumberPics(digit), x + i*20, 20, 20, 30, 0, 0, 1)
        i = i + 1
    WEND
END FUNCTION

' 绘制游戏结束标语
FUNCTION DrawGameOver()
    DIM picW, picH
    picW = GETPICWID(g_GameOverPic)
    picH = GETPICHGT(g_GameOverPic)
    ' 在屏幕中央显示游戏结束标语
    SHOWPIC(page, g_GameOverPic, (SCREEN_WIDTH - picW) / 2, (SCREEN_HEIGHT - picH) / 2, picW, picH, 0, 0, 1)
END FUNCTION

' 渲染游戏
FUNCTION RenderGame()
    FILLPAGE(page, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, &H000000)
    SHOWPIC(page, g_Background, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 1)
    
    ' 如果游戏未开始，只显示开始提示
    IF g_GameStart = 0 THEN
        DrawGameStart()
    ELSE
        ' 游戏进行中，显示所有游戏元素
        DrawPipes()
        DrawBird()
        DrawScore()
    END IF
    
    ' 显示地面
    SHOWPIC(page, g_GroundPic, g_GroundX, SCREEN_HEIGHT - 70, SCREEN_WIDTH, 70, 0, 0, 1)
    SHOWPIC(page, g_GroundPic, g_GroundX + SCREEN_WIDTH, SCREEN_HEIGHT - 70, SCREEN_WIDTH, 70, 0, 0, 1)
    
    ' 如果游戏未结束，更新地面位置
    IF g_GameOver = 0 THEN
        g_GroundX = g_GroundX - GROUND_SPEED
        IF g_GroundX <= -SCREEN_WIDTH THEN g_GroundX = 0
    END IF
    
    ' 如果游戏结束，显示游戏结束标语
    IF g_GameOver THEN
        DrawGameOver()
    ELSE
        ' 如果游戏未开始，不更新游戏状态
        IF g_GameStart = 1 THEN
            ' 生成新管道
            IF TIMER - g_LastPipeSpawn > PIPE_SPAWN_INTERVAL THEN
                SpawnPipe()
                g_LastPipeSpawn = TIMER
            END IF
            
            ' 更新管道位置
            UpdatePipes()
        END IF
    END IF
    
    ' 更新小鸟位置
    UpdateBird()
    
    ' 更新计时器
    TIMER = TIMER + 1
    
    FLIPPAGE(page)
END FUNCTION

' 主循环
FUNCTION MainLoop()
    WHILE 1
        IF KEYPRESS(&h1B) THEN RETURN  ' ESC键退出
        
        ' 如果游戏结束，等待空格键重新开始
        IF g_GameOver THEN
            IF KEYPRESS(32) THEN  ' 空格键重新开始
                InitGame()
            END IF
        END IF
        
        RenderGame()
        MSDELAY(16)
    WEND
END FUNCTION

InitGame()
MainLoop()