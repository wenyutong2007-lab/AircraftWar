AircraftWar 飞机大战
任务 B 操作与交接说明

一、第一次运行（Windows / Qt Creator）

1. 将下载的 ZIP “全部解压”。打开解压后的 AircraftWar 文件夹，可以看到 AircraftWar.pro、gamewidget.ui、assets 等文件。保留整个文件夹。
2. 打开你平时写 Qt 作业用的 Qt Creator，点“文件 → 打开文件或项目”（有的版本叫“打开项目”）。选择 AircraftWar.pro，点“打开”。
3. 如果出现 Configure Project（配置项目），勾选平时上课用的 Desktop Qt 套件，例如 Desktop Qt 6.x MinGW 64-bit 或 Qt 5.15 Desktop，点击“配置项目”。工程使用 C++17、qmake 和 Qt Widgets。
4. 点左下角绿色三角形，或者按 Ctrl+R。缓一会儿会弹出带星空、粉色边框和 START GAME 按钮的游戏窗口。
5. 如果只看到了一个代码页，先看左侧项目树是否出现 AircraftWar。如果没有，重新打开 AircraftWar.pro。若“配置项目”没有可选的 Desktop 套件，先查看你之前能运行的 Qt 作业用的是哪个套件，然后在本工程选择同一套件。仅装有 Qt Creator 时，用 Qt Maintenance Tool 添加桌面 Qt 和相应编译器。

二、试玩和验收

• 开始和移动：点 START GAME，用方向键或 W/A/S/D 移动，按住空格连续射击。机身遇到窗口边缘会停下。
• 充能：第一次玩时飞机先停在中线，按住空格。前三架敌机沿中线飞来。第三次击中后，左上角显示 SCORE 0300 和 BEACON 3/3 [E] DEPLOY。
• 定点射击：继续按住空格，按一下 E，再按住右方向键。飞机移向右侧，新子弹仍从原来的中线发出，分数下方显示剩余秒数。信标期间击中敌机仍然加分，能量保持为零。
• 暂停和恢复：在信标倒计时还剩约两秒时点右上角暂停，等五秒，再点 RESUME，重新按住空格。飞机和敌机接着移动，信标从刚才的剩余时间继续倒数。用完四秒游戏时间后，下一发从飞机当前机头射出。Esc 也能暂停或继续。
• 重开：从暂停菜单选 RESTART，子弹、敌机、命中特效、能量、信标和本局分数都会重置。EXIT 返回开始界面。
• 结算：重新开局后把飞机留在中线，松开空格，等敌机撞到机身，进入 GAME OVER。左边显示本局分数，右边显示历史最高。PLAY AGAIN 再开一局，MAIN MENU 回到开始界面。最高分在本机保存。

三、任务 B 的代码放在哪里（交给 C）

• AircraftWar.pro 为项目入口，告诉 Qt Creator 需要编译哪些源文件、Designer 界面和资源。
• gamewidget.ui 保存 A 的 1440 × 900 界面布局，可以直接在 Qt Designer 里改。开始、进行中和结束各有一个页面；暂停菜单叠加在“进行中”页面上。
• assets/、resources.qrc 和 theme.qss 保存素材、资源路径和控件外观。程序使用内置资源加载图片。
• game.h 集中列出分值、充能上限和信标时长。game.cpp 的 Game::step() 在每一小步更新游戏，movePlayer() 移动战机，spawnEnemy() 产生敌机，resolveHits() 判定命中、计分和撞机。
• Game::deployBeacon() 在能量充满时保存机头坐标，并设置 4000 毫秒有效期。Game::fire() 每发射一枚新子弹，都先看信标是否仍有效，再选固定坐标或当前机头。
• gamewidget.cpp 把键盘和按钮接到游戏逻辑。GameWidget::tick() 获取两帧之间经过的时间；GameWidget::paintEvent() 把背景和各个角色画出来。syncScreen() 切换开始、游戏、暂停和结算，使用 QSettings 保存结算后的最高分。
• main.cpp 创建窗口并进入 Qt 事件循环。

四、试着自己改一行

关闭游戏窗口，在 Qt Creator 左侧展开 Headers（头文件），双击 game.h。按 Ctrl+F 搜索 PointsPerEnemy，把它的值由 100 改为 200。按 Ctrl+S 保存，按 Ctrl+R 再运行。这次击落第一架敌机时，左上角应显示 SCORE 0200，而信标能量仍然只加一格。演示完可改回 100、保存并重新运行。

五、交接给 C

把包含 AircraftWar.pro、.cpp、.h、.ui、.qrc、.qss、assets 和本说明的工程文件夹打包给 C。C 打开 .pro 即可用同一份工程复现。在报告中可用“中线放信标 → 飞到右侧 → 中线继续出弹 → 暂停恢复 → 到期切回机头”来解释这个玩法。

六、设置与反馈

开始游戏后按 Esc。在暂停菜单中打开 OPTIONS，可分别调整难度、移速、射速。SAVE 保存到本机并返回暂停菜单，RESUME 后按新参数继续。CANCEL 或关闭窗口放弃本次改动。DEFAULTS 将三个选项重置为普通档，点 SAVE 生效。重开和重新启动会读取保存的选项。
难度 Easy / Normal / Hard 对应敌机速度 165 / 225 / 310 像素每秒，生成间隔 1150 / 850 / 600 毫秒。
移动速度 Slow / Normal / Fast 对应 340 / 485 / 650 像素每秒。
射击频率 Slow / Normal / Fast 对应每发间隔 240 / 155 / 100 毫秒。
各难度共用最高分。修改设置不会重置分数、能量或信标倒计时。

暂停菜单中点 GIVE FEEDBACK，输入意见后点 SAVE TXT。只有空白时无法保存。系统在当前用户的“文档”目录下创建 AircraftWar/Feedback，每次单独生成一个 UTF-8 文本文件，包含日期时间、分数和反馈内容。保存成功后弹窗显示实际路径，失败后可以继续编辑重试。内容只保存在本机。

界面文件为 options.ui、feedback.ui。gamewidget.cpp 中 showOptions() 和 showFeedback() 负责弹窗及保存，game.cpp 中 setOptions() 和每帧更新逻辑负责应用参数。
