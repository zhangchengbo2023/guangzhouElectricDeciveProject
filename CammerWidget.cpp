#include "CammerWidget.h"
#include "ui_cammerwidget.h"
#include <QsLog/QsLog.h>
#include <QDebug>
#include <QFileDialog>
#include <QMessageBox>
#include <QTimer>
//#include "controller.h"
#define DEFAULT_SHOW_RATE (30) // 默认显示帧率 | defult display frequency
#define DEFAULT_ERROR_STRING ("N/A")
#define MAX_FRAME_STAT_NUM (50)
#define MIN_LEFT_LIST_NUM (2)
#define MAX_STATISTIC_INTERVAL (5000000000) // List的更新时与最新一帧的时间最大间隔 |  The maximum time interval between the update of list and the latest frame
using namespace HalconCpp;
// 取流回调函数
// get frame callback function
static void FrameCallback(IMV_Frame* pFrame, void* pUser)
{
    CammerWidget* pCammerWidget = (CammerWidget*)pUser;
    if (!pCammerWidget)
    {
        printf("pCammerWidget is NULL!\n");
        return;
    }

    CFrameInfo frameInfo;
    frameInfo.m_nWidth = (int)pFrame->frameInfo.width;
    frameInfo.m_nHeight = (int)pFrame->frameInfo.height;
    frameInfo.m_nBufferSize = (int)pFrame->frameInfo.size;
    frameInfo.m_nPaddingX = (int)pFrame->frameInfo.paddingX;
    frameInfo.m_nPaddingY = (int)pFrame->frameInfo.paddingY;
    frameInfo.m_ePixelType = pFrame->frameInfo.pixelFormat;
    frameInfo.m_pImageBuf = (unsigned char *)malloc(sizeof(unsigned char) * frameInfo.m_nBufferSize);
    frameInfo.m_nTimeStamp = pFrame->frameInfo.timeStamp;

    // 内存申请失败，直接返回
    // memory application failed, return directly
    if (frameInfo.m_pImageBuf != NULL)
    {
        memcpy(frameInfo.m_pImageBuf, pFrame->pData, frameInfo.m_nBufferSize);

        if (pCammerWidget->m_qDisplayFrameQueue.size() > 16)
        {
            CFrameInfo frameOld;
            if (pCammerWidget->m_qDisplayFrameQueue.get(frameOld))
            {
                free(frameOld.m_pImageBuf);
                frameOld.m_pImageBuf = NULL;
            }
        }

        pCammerWidget->m_qDisplayFrameQueue.push_back(frameInfo);
    }

    pCammerWidget->recvNewFrame(pFrame->frameInfo.size);
}

// 显示线程
// display thread
static unsigned int __stdcall displayThread(void* pUser)
{
    CammerWidget* pCammerWidget = (CammerWidget*)pUser;
    if (!pCammerWidget)
    {
        printf("pCammerWidget is NULL!\n");
        return -1;
    }

    pCammerWidget->display();

    return 0;
}

int CammerWidget::init()
{
//    MvpBcChannelParam bcChannelParam = {0};
//       bcChannelParam.imgHeight =3648;
//       bcChannelParam.imgWidth =5472;
//       //DH_CALL(mvpBcCreate(&handle, &bcChannelParam));
//       int ret = mvpBcCreate(&handle, &bcChannelParam);
//       qDebug()<<"mvpBcCreate ret:"<<ret;
//       // 5、根据需要配置参数
//       MvpBcConfigParam bcConfig = { 0 };
//       int error = (mvpBcGetConfig(handle, &bcConfig));    // 获取默认参数
//       qDebug()<<"getConfigError = "<<error;
//     // bcConfig.signPolarity=2;
//       bcConfig.codeType = MVP_CODE128_CODE | MVP_CODE39_CODE| MVP_EAN8_CODE
//                           | MVP_UPCA_CODE | MVP_UPCE_CODE | MVP_CODE93_CODE
//                           | MVP_ITF25_CODE | MVP_CODABAR_CODE | MVP_EAN13_CODE
//                           | MVP_GS1_CODE128_CODE| MVP_ITF25_CODE |MVP_MSI_CODE| MVP_CHINAPOST_CODE
//                           | MVP_CODE11_CODE |MVP_INDUSTRIAL25_CODE |MVP_MATRIX2OF5_CODE

//                               ;     // 条码使能开关
//       bcConfig.codeNum = 3;                 // 需要识别的符合过滤条件的条码数量
//       bcConfig.max1DCodeNum = 3;       // 视野中最多可能出现的一维码的数量
//       error = (mvpBcSetConfig(handle, &bcConfig));
//       qDebug()<<"srtConfigError = "<<error;
    mvpCreateEmptyImage(&Mvpimage);//在外部第一次初始化图像
    bcChannelParam.imgWidth = 4000;
    bcChannelParam.imgHeight = 5000;
    //void* tempHandle = NULL;
    int error = mvpBcCreate(&MvpHandle,&bcChannelParam);
    //MvpBcConfigParam bcConfig = { 0 };
    error = (mvpBcGetConfig(MvpHandle, &bcConfig));    // 获取默认参数
    qDebug()<<"getConfigError = "<<error;
  // bcConfig.signPolarity=2;
    bcConfig.codeType = MVP_CODE128_CODE | MVP_CODE39_CODE| MVP_EAN8_CODE
                        | MVP_UPCA_CODE | MVP_UPCE_CODE | MVP_CODE93_CODE
                        | MVP_ITF25_CODE | MVP_CODABAR_CODE | MVP_EAN13_CODE
                        | MVP_GS1_CODE128_CODE| MVP_ITF25_CODE |MVP_MSI_CODE| MVP_CHINAPOST_CODE
                        | MVP_CODE11_CODE |MVP_INDUSTRIAL25_CODE |MVP_MATRIX2OF5_CODE

                            ;     // 条码使能开关
    bcConfig.codeNum = 3;                 // 需要识别的符合过滤条件的条码数量
    bcConfig.max1DCodeNum = 3;       // 视野中最多可能出现的一维码的数量
    bcConfig.signPolarity = 0;
    bcConfig.sizeMaxWidth = 1000;
    error = (mvpBcSetConfig(MvpHandle, &bcConfig));
    return error;
    //return 0;
}

CammerWidget::CammerWidget(QWidget *parent) :
    QWidget(parent)
    ,ui(new Ui::CammerWidget)
    , m_currentCameraKey("")
    , m_devHandle(NULL)
    , m_nDisplayInterval(0)
    , m_nFirstFrameTime(0)
    , m_nLastFrameTime(0)
    , m_nTotalFrameCount(0)
    , m_bNeedUpdate(true)
    , m_isExitDisplayThread(false)
    , m_threadHandle(NULL)
{
    ui->setupUi(this);
    ui->btn_softTrigger->setVisible(false);
    ui->btn_softTrigger_excute->setVisible(false);
    //ui->pushButton_selectImage->setVisible(false);
    ui->pushButton_gnerate->setVisible(false);
    m_loc_1=new LocationArithmetic;
    qthalconwin=new QtHalconWin(ui->widget);
    qRegisterMetaType<uint64_t>("uint64_t");
    connect(this, SIGNAL(signalShowImage(unsigned char*, int, int, uint64_t)), this, SLOT(ShowImage(unsigned char*, int, int, uint64_t)));
    //connect(this, SIGNAL(signalShowImage(unsigned char*, int, int, uint64_t)), this, SLOT(HalConProcess(unsigned char*, int, int, uint64_t)));

    ui->label_pixmap->setVisible(false);
    // 默认显示30帧
    // defult display 30 frames
    setDisplayFPS(DEFAULT_SHOW_RATE);

    m_elapsedTimer.start();

    // 启动显示线程
    // start display thread
    m_threadHandle = (HANDLE)_beginthreadex(NULL,
        0,
        displayThread,
        this,
        CREATE_SUSPENDED,
        NULL);

    if (!m_threadHandle)
    {
        printf("Failed to create display thread!\n");
    }
    else
    {
        ResumeThread(m_threadHandle);

        m_isExitDisplayThread = false;
    }

    //ui->label_pixmap->setVisible(false);
    CreateCodeModel();
    int ret = init();
    qDebug()<<"mvp init result:"<<ret;

//    try {
//        QString filePath = QFileDialog::getOpenFileName(nullptr, "Select Image", "", "Images (*.job *.jpg *.bmp *.png)");
//        if(filePath.isEmpty()){
//           QMessageBox::information(nullptr, "failed", "没有检测到图片文件，请导入图片后再制作模型");

//        }
//        qDebug()<<"path:"<<filePath;
//            project = MvpProject::open(filePath.toStdString().c_str());
//            if(project)
//            {
//                QMessageBox::about(NULL, "About", "open succeed!");
//                //(*project)["1"]->registerCallBack(&CammerWidget::MvpResultFunc,this);
//            }else{
//                QMessageBox::about(NULL, "About", "open failed!");
//            }

//      } catch (...) {
//          QMessageBox::about(NULL, "About", "error!");
//      }
}



CammerWidget::~CammerWidget()
{
    CameraStop();
    // 关闭显示线程
    // close display thread
    m_isExitDisplayThread = true;
    WaitForSingleObject(m_threadHandle, INFINITE);
    CloseHandle(m_threadHandle);
    mvpReleaseImage(&Mvpimage);//析构时释放图像
    mvpBcRelease(&MvpHandle);//释放handle
    delete ui;
}

void CammerWidget::initCameraList()
{
    int ret = IMV_OK;
    ret = IMV_EnumDevices(&m_deviceInfoList, interfaceTypeAll);
    if (IMV_OK != ret)
    {
        qDebug()<<"Enumeration devices failed! ErrorCode:"<< ret;
        return;
    }
    if (m_deviceInfoList.nDevNum < 1)
    {
        QLOG_DEBUG()<<"2D camera not found";
        ui->btn_openCamera->setEnabled(false);
        ui->comboBox_camerlist->setEnabled(false);

        ui->btn_openCamera->setEnabled(false);

    }else{
        ui->comboBox_camerlist->setEnabled(true);
        ui->btn_openCamera->setEnabled(true);


        for(unsigned int i = 0; i < m_deviceInfoList.nDevNum; i++){
            ui->comboBox_camerlist->addItem(m_deviceInfoList.pDevInfo[i].cameraKey);
        }
        SetCamera(m_deviceInfoList.pDevInfo[0].cameraKey);
    }
    ui->btn_closeCamera->setEnabled(false);
    ui->btn_startGrab->setEnabled(false);
    ui->btn_stopGrab->setEnabled(false);
}

// 设置曝光
// set exposeTime
bool CammerWidget::SetExposeTime(double dExposureTime)
{
    int ret = IMV_OK;

    ret = IMV_SetDoubleFeatureValue(m_devHandle, "ExposureTime", dExposureTime);
    if (IMV_OK != ret)
    {
        printf("set ExposureTime value = %0.2f fail, ErrorCode[%d]\n", dExposureTime, ret);
        return false;
    }

    return true;
}

// 设置增益
// set gain
bool CammerWidget::SetAdjustPlus(double dGainRaw)
{
    int ret = IMV_OK;

    ret = IMV_SetDoubleFeatureValue(m_devHandle, "GainRaw", dGainRaw);
    if (IMV_OK != ret)
    {
        printf("set GainRaw value = %0.2f fail, ErrorCode[%d]\n", dGainRaw, ret);
        return false;
    }

    return true;
}

// 打开相机
// open camera
bool CammerWidget::CameraOpen(void)
{
    int ret = IMV_OK;

    if (m_currentCameraKey.length() == 0)
    {
        printf("open camera fail. No camera.\n");
        return false;
    }

    if (m_devHandle)
    {
        printf("m_devHandle is already been create!\n");
        return false;
    }
    QByteArray cameraKeyArray = m_currentCameraKey.toLocal8Bit();
    char* cameraKey = cameraKeyArray.data();

    ret = IMV_CreateHandle(&m_devHandle, modeByCameraKey, (void*)cameraKey);
    if (IMV_OK != ret)
    {
        printf("create devHandle failed! cameraKey[%s], ErrorCode[%d]\n", cameraKey, ret);
        return false;
    }

    // 打开相机
    // Open camera
    ret = IMV_Open(m_devHandle);
    if (IMV_OK != ret)
    {
        printf("open camera failed! ErrorCode[%d]\n", ret);
        return false;
    }

    return true;
}

// 关闭相机
// close camera
bool CammerWidget::CameraClose(void)
{
    int ret = IMV_OK;

    if (!m_devHandle)
    {
        printf("close camera fail. No camera.\n");
        return false;
    }

    if (false == IMV_IsOpen(m_devHandle))
    {
        printf("camera is already close.\n");
        return false;
    }

    ret = IMV_Close(m_devHandle);
    if (IMV_OK != ret)
    {
        printf("close camera failed! ErrorCode[%d]\n", ret);
        return false;
    }

    ret = IMV_DestroyHandle(m_devHandle);
    if (IMV_OK != ret)
    {
        printf("destroy devHandle failed! ErrorCode[%d]\n", ret);
        return false;
    }

    m_devHandle = NULL;

    return true;
}

// 开始采集
// start grabbing
bool CammerWidget::CameraStart()
{
    int ret = IMV_OK;

    if (IMV_IsGrabbing(m_devHandle))
    {
        printf("camera is already grebbing.\n");
        qDebug()<<"camera is already grebbing.";
        return false;
    }


    ret = IMV_AttachGrabbing(m_devHandle, FrameCallback, this);
    if (IMV_OK != ret)
    {
        printf("Attach grabbing failed! ErrorCode[%d]\n", ret);
        qDebug()<<"Attach grabbing failed! ErrorCode"<<ret;
        return false;
    }

    ret = IMV_StartGrabbing(m_devHandle);
    if (IMV_OK != ret)
    {
        printf("start grabbing failed! ErrorCode[%d]\n", ret);
        qDebug()<<"start grabbing failed! ErrorCode"<<ret;
        return false;
    }

    return true;
}

// 停止采集
// stop grabbing
bool CammerWidget::CameraStop()
{
    int ret = IMV_OK;
    if (!IMV_IsGrabbing(m_devHandle))
    {
        printf("camera is already stop grebbing.\n");
        return false;
    }

    ret = IMV_StopGrabbing(m_devHandle);
    if (IMV_OK != ret)
    {
        printf("Stop grabbing failed! ErrorCode[%d]\n", ret);
        return false;
    }

    // 清空显示队列
    // clear display queue
    CFrameInfo frameOld;
    while (m_qDisplayFrameQueue.get(frameOld))
    {
        free(frameOld.m_pImageBuf);
        frameOld.m_pImageBuf = NULL;
    }

    m_qDisplayFrameQueue.clear();

    return true;
}

// 切换采集方式、触发方式 （连续采集、外部触发、软件触发）
// Switch acquisition mode and triggering mode (continuous acquisition, external triggering and software triggering)
bool CammerWidget::CameraChangeTrig(ETrigType trigType)
{
    int ret = IMV_OK;

    if (trigContinous == trigType)
    {
        // 设置触发模式
        // set trigger mode
        ret = IMV_SetEnumFeatureSymbol(m_devHandle, "TriggerMode", "Off");
        if (IMV_OK != ret)
        {
            printf("set TriggerMode value = Off fail, ErrorCode[%d]\n", ret);
            return false;
        }
    }
    else if (trigSoftware == trigType)
    {
        // 设置触发器
        // set trigger
        ret = IMV_SetEnumFeatureSymbol(m_devHandle, "TriggerSelector", "FrameStart");
        if (IMV_OK != ret)
        {
            printf("set TriggerSelector value = FrameStart fail, ErrorCode[%d]\n", ret);
            return false;
        }

        // 设置触发模式
        // set trigger mode
        ret = IMV_SetEnumFeatureSymbol(m_devHandle, "TriggerMode", "On");
        if (IMV_OK != ret)
        {
            printf("set TriggerMode value = On fail, ErrorCode[%d]\n", ret);
            return false;
        }

        // 设置触发源为软触发
        // set triggerSource as software trigger
        ret = IMV_SetEnumFeatureSymbol(m_devHandle, "TriggerSource", "Software");
        if (IMV_OK != ret)
        {
            printf("set TriggerSource value = Software fail, ErrorCode[%d]\n", ret);
            return false;
        }
    }
    else if (trigLine == trigType)
    {
        // 设置触发器
        // set trigger
        ret = IMV_SetEnumFeatureSymbol(m_devHandle, "TriggerSelector", "FrameStart");
        if (IMV_OK != ret)
        {
            printf("set TriggerSelector value = FrameStart fail, ErrorCode[%d]\n", ret);
            return false;
        }

        // 设置触发模式
        // set trigger mode
        ret = IMV_SetEnumFeatureSymbol(m_devHandle, "TriggerMode", "On");
        if (IMV_OK != ret)
        {
            printf("set TriggerMode value = On fail, ErrorCode[%d]\n", ret);
            return false;
        }

        // 设置触发源为Line1触发
        // set trigggerSource as Line1 trigger
        ret = IMV_SetEnumFeatureSymbol(m_devHandle, "TriggerSource", "Line1");
        if (IMV_OK != ret)
        {
            printf("set TriggerSource value = Line1 fail, ErrorCode[%d]\n", ret);
            return false;
        }
    }

    return true;
}

// 执行一次软触发
// execute one software trigger
bool CammerWidget::ExecuteSoftTrig(void)
{
    QLOG_DEBUG()<<"ExecuteSoftTrig...";
    int ret = IMV_OK;

    ret = IMV_ExecuteCommandFeature(m_devHandle, "TriggerSoftware");
    if (IMV_OK != ret)
    {
        QLOG_DEBUG()<<"ExecuteSoftTrig fail, ErrorCode:";
        QLOG_DEBUG()<<ret;
        return false;
    }
    QLOG_DEBUG()<<"ExecuteSoftTrig success.";
    //printf("ExecuteSoftTrig success.\n");
    return true;
}

// 设置当前相机
// set current camera
void CammerWidget::SetCamera(const QString& strKey)
{
    m_currentCameraKey = strKey;
}

void CammerWidget::generateTemplate()
{



}

bool CammerWidget::LoadImageToHObject(HObject &ho_Image)
{
    // 使用 QFileDialog 选择图像文件
        QString filePath = QFileDialog::getOpenFileName(nullptr, "Select Image", "", "Images (*.jpeg *.jpg *.bmp *.tif)");

        if (!filePath.isEmpty()) {
            // 将 QString 转换为 std::string
            std::string imagePath = filePath.toStdString();

            // 使用 ReadImage 读取图像文件
            ReadImage(&ho_Image, imagePath.c_str());
            return true;
        }else{
            return false;
        }

}


void CammerWidget::ConvertToHObject(HObject *hImage, unsigned char *pRgbFrameBuf, int nWidth, int nHeight)
{
    HTuple hv_Width_img = nWidth;
    HTuple hv_Height_img = nHeight;
    HTuple hv_Pointer_img = reinterpret_cast<Hlong>(pRgbFrameBuf);
    //RGB888
    //GenImageInterleaved(hImage,(Hlong)pRgbFrameBuf, "rgb",nWidth,nHeight, 0,"byte",0,0,0,0,-1,0);
    GenImage1(hImage,"byte" , nWidth,nHeight,(Hlong)pRgbFrameBuf);

}

QString CammerWidget::openImageFileDialog(QWidget *parent)
{
    QString filePath = QFileDialog::getOpenFileName(
            parent,
            "选择图片文件",
            "",
            "Image Files (*.png *.jpg *.bmp);;All Files (*)"
        );

    return filePath;
}

bool CammerWidget::loadImageToRgbBuffer()
{

    //这里是把本地图片转为SDK数据流 在进行测试 模拟相机图片数据
    QString filePath = QFileDialog::getOpenFileName(nullptr, "Select Image", "", "Images (*.jpeg *.jpg *.bmp *.tif)");
    QImage image(filePath);
        if (image.isNull()) {

            //判断一下导入的图片是否为空
            HTuple numCount;
            HalconCpp::CountObj(CurrentImage, &numCount);
            if(numCount==0)
            {
                QMessageBox::information(nullptr, "failed", "没有检测到图片，请导入图片后再模拟测试");
                return false;  // 加载失败
            }

        }
        qDebug()<<filePath;
        // 确保图片格式为 RGB888
        if (image.format() != QImage::Format_RGB888) {
            //qDebug()<<"pixel format";
            image = image.convertToFormat(QImage::Format_RGB888);
        }else{
            qDebug()<<"pixel format Format_RGB888";
        }

        // 获取图片宽度和高度
        int nWidth = image.width();
        int nHeight = image.height();
        qDebug()<<"nwidth"<<nWidth;
        qDebug()<<"nHeight"<<nHeight;
        // 计算所需的缓冲区大小（宽度 * 高度 * 3）
        int bufferSize = nWidth * nHeight * 3;

        // 为 pRgbFrameBuf 分配内存
        unsigned char *pRgbFrameBuf = new unsigned char[bufferSize];

        // 复制图像数据到 pRgbFrameBuf
        memcpy(pRgbFrameBuf, image.bits(), bufferSize);

        HalConProcess(pRgbFrameBuf, nWidth, nHeight);
        free(pRgbFrameBuf);

        return true;  // 成功加载并转换图片
}

void CammerWidget::CreateCodeModel()
{
    CreateBarCodeModel("min_code_length", 16, &hv_BarCodeHandle);
    SetBarCodeParam(hv_BarCodeHandle, "num_scanlines", 10);
    SetBarCodeParam(hv_BarCodeHandle, "quiet_zone", "true");
}

void CammerWidget::writeExcel(const QString &filePath, const QList<QPair<QString, QString> > &dataList)
{
    QAxObject excel("Excel.Application");
        excel.setProperty("Visible", false); // 不显示 Excel 窗口
        excel.setProperty("DisplayAlerts", false); // **关闭 Excel 弹窗**
        QAxObject *workbooks = excel.querySubObject("Workbooks");
        QAxObject *workbook = nullptr;
        QAxObject *sheet = nullptr;

        if (QFile::exists(filePath)) {
            // **如果文件存在，则打开文件**
            workbook = workbooks->querySubObject("Open(const QString&)", QDir::toNativeSeparators(filePath));
            sheet = workbook->querySubObject("Sheets(int)", 1); // 选择第一张表
        } else {
            // **如果文件不存在，则新建文件**
            workbook = workbooks->querySubObject("Add");
            sheet = workbook->querySubObject("Sheets(int)", 1); // 选择第一张表

            // 设置第一列 (编号) 为文本格式，防止科学计数法
            QAxObject *columnA = sheet->querySubObject("Columns(const QString&)", "A:A");
            columnA->setProperty("NumberFormat", "@"); // "@" 代表文本格式

            // **写入标题**
            sheet->querySubObject("Cells(int,int)", 1, 1)->setProperty("Value", "编号");
            sheet->querySubObject("Cells(int,int)", 1, 2)->setProperty("Value", "时间");
        }

        QAxObject *usedRange = sheet->querySubObject("UsedRange");
            QAxObject *rows = usedRange->querySubObject("Rows");
            int lastRow = rows->property("Count").toInt();  // 获取已使用的行数
            int startRow = lastRow + 1;  // 从下一行开始写入
        qDebug()<<"write excel startRow:"<<startRow;
        // **开始追加数据**
        for (const auto &data : dataList) {
            sheet->querySubObject("Cells(int,int)", startRow, 1)->setProperty("Value", data.first);  // 写入编号
            sheet->querySubObject("Cells(int,int)", startRow, 2)->setProperty("Value", data.second); // 写入时间
            startRow++;
        }

        // **保存并关闭**
        // **强制 Excel 处理所有待执行的操作**
            //excel.dynamicCall("DoEvents()");

            // **直接保存，避免弹窗**
            workbook->dynamicCall("Save()");

            // **关闭工作簿并释放**
            workbook->dynamicCall("Close()");
            delete workbook;

            // **退出 Excel，释放资源**
            excel.dynamicCall("Quit()");
            delete workbooks;
            qDebug()<<"write end";
}

// 显示
// diaplay
bool CammerWidget::ShowImage(unsigned char* pRgbFrameBuf, int nWidth, int nHeight, uint64_t nPixelFormat)
{
    QLOG_DEBUG()<<"ShowImage";
    ConvertToHObject(&CurrentImage,pRgbFrameBuf,nWidth,nHeight);
    qthalconwin->devDisplay(CurrentImage);
    QImage image;
    if (NULL == pRgbFrameBuf ||
        nWidth == 0 ||
            nHeight == 0)
        {
            qDebug()<<"image is invalid";
            printf("%s image is invalid.\n", __FUNCTION__);
            return false;
        }
        if (gvspPixelMono8 == nPixelFormat)
        {
            QLOG_DEBUG()<<"ShowImage get SDK image pixelFormat :Format_Grayscale8";
            image = QImage(pRgbFrameBuf, nWidth, nHeight, QImage::Format_Grayscale8);
        }
        else
        {
            QLOG_DEBUG()<<"ShowImage get SDK image pixelFormat :Format_RGB888";
            image = QImage(pRgbFrameBuf,nWidth, nHeight, QImage::Format_RGB888);
        }

        // 将QImage的大小收缩或拉伸，与label的大小保持一致。这样label中能显示完整的图片
        // Shrink or stretch the size of Qimage to match the size of the label. In this way, the complete image can be displayed in the label
        QImage imageScale = image.scaled(QSize(ui->label_pixmap->width(), ui->label_pixmap->height()));
        QPixmap pixmap = QPixmap::fromImage(imageScale);
        //ui->label_pixmap->setPixmap(pixmap);
       //发送image到存图模块

        HalConProcess(pRgbFrameBuf, nWidth, nHeight);

        emit CameraImage(image);
        free(pRgbFrameBuf);

        return true;

    }
static int QimageToMvpimage(const QImage& qimg,MvpImage& Mvpimage,bool dec)
{
    if(dec)
       {
       QImage tempimage1 = qimg.convertToFormat(QImage::Format_RGB888);
           uint8_t *imageDataPtr = new byte[tempimage1.width() * 3 * tempimage1.height()]{0};
           int MvpImageLineWidth = tempimage1.width() * 3;
           {
               for (int i = 0; i < tempimage1.height(); i++)
               {
                   byte* Lineimage = imageDataPtr + (i * MvpImageLineWidth);
                   memcpy(Lineimage, tempimage1.scanLine(i), MvpImageLineWidth);
               }
           }
           int error= mvpGenImageInterleaved(&Mvpimage, imageDataPtr, MVP_COLOR_SPACE_RGB, MVP_IMGDTP_U8, tempimage1.width(),tempimage1.height(),
                                               -1, MVP_IMGDTP_U8,0,0,0,0,-1,0);
           delete[]imageDataPtr;
             return error;
       }else{
           QImage tempimage1 = qimg.convertToFormat(QImage::Format_Grayscale8);
               uint8_t *imageDataPtr = new byte[tempimage1.width()  * tempimage1.height()]{0};
               int MvpImageLineWidth = tempimage1.width();
               {
                   for (int i = 0; i < tempimage1.height(); i++)
                   {
                       byte* Lineimage = imageDataPtr + (i * MvpImageLineWidth);
                       memcpy(Lineimage, tempimage1.scanLine(i), MvpImageLineWidth);
                   }
               }
               int error= mvpGenImage1(&Mvpimage, MVP_IMGDTP_U8,tempimage1.height(), tempimage1.width(), imageDataPtr);
               delete[]imageDataPtr;
                 return error;
       }




}
void CammerWidget::HalConProcess(unsigned char *pRgbFrameBuf, int nWidth, int nHeight)
{

    ConvertToHObject(&CurrentImage,pRgbFrameBuf,nWidth,nHeight);
    qthalconwin->devDisplay(CurrentImage);


    HObject  ho_codeObject, ho_Rectangle;
       HObject  ho_ObjectSelected, ho_ImageReduced, ho_ImagePart;
       HObject  ho_SymbolRegions;

       // Local control variables
       HTuple  hv_Local_code, hv_Asset_code, hv_Other_code;
       HTuple  hv_PreprocessParamFileName, hv_RetrainedModelFileName;
       HTuple  hv_BatchSizeInference, hv_MinConfidence, hv_MaxOverlap;
       HTuple  hv_MaxOverlapClassAgnostic;
       HTuple  hv_ImageFiles, hv_Index, hv_Width;
       HTuple  hv_Height, hv_DLSampleBatch, hv_DLResultBatch, hv_zoomX;
       HTuple  hv_zoomY, hv_row1, hv_col1, hv_row2, hv_col2, hv_Number;
       HTuple  hv_Index1, hv_DecodedDataStrings, hv_BarCodeResults;
       HTuple  hv_Length, hv_Length1, hv_Index2;
       //MvpImage MI;
        packages.clear();

       try {

           HObject ho_Rectangle= m_loc_1->codejiance(CurrentImage);
           //qDebug()<<"codejiance success";
           CountObj(ho_Rectangle, &hv_Number);
           qthalconwin->devDisplay(ho_Rectangle);

       if(hv_Number.I()!=0)
        {
               HTuple end_val66 = hv_Number;
               HTuple step_val66 = 1;

           for (hv_Index1=1; hv_Index1.Continue(end_val66, step_val66); hv_Index1 += step_val66)
           {



             SelectObj(ho_Rectangle, &ho_ObjectSelected, hv_Index1);
             ReduceDomain(CurrentImage, ho_ObjectSelected, &ho_ImageReduced);
             CropDomain(ho_ImageReduced, &ho_ImagePart);


             QImage QI = HObject2QImage(ho_ImagePart);

             QimageToMvpimage(QI,Mvpimage, false);
             MvpBcProcessParam bcProcessParam;
             bcProcessParam.img = &Mvpimage;//MI图像为深拷贝需要使用后手动释放
             bcProcessParam.roi = NULL;
             MvpBcProcessResult result;

             DevInfo dev;
             QList<QString> codes;
             codes.clear();
              //获取结果
              mvpBcProcess(MvpHandle, &bcProcessParam, &result);
                 int num=result.nBarCode;
                 qDebug()<<" HalConProcess dev num:"<<num;
                for (int i=0;i<num;i++) {

                     QString code = QString(result.pBarCode[i].code);
                     qDebug()<<"list index:"<<i<<",code"<<code;
                     codes<<code;
                     if(code.size()>20){
                        //dev.devCode_Unique = code;
                        dev.devCode_Assert = code;

                     }
                     if(10 < code.size() && (20 > code.size())){

                        dev.devCode_Local = code;


                     }
                     if(0 < code.size() && (10 >= code.size())){
                         //10位码
                         dev.devCode_Other = code;

                     }
                };


             //保留最长的条码
                auto longest = std::max_element(codes.begin(), codes.end(),
                    [](const QString& a, const QString& b) {
                        return a.length() < b.length();
                    });

                if (longest != codes.end()) {
                    //qDebug() << "最长的字符串是:" << *longest;
                    dev.devCode_Unique = *longest;
                    //qDebug() << "长度:" << longest->length();
                    qDebug()<<" code max length:"<<dev.devCode_Unique.length()<<", unique code:"<<dev.devCode_Unique;
                }

            QString devPath = "../DevIMG/" + QString(result.pBarCode->code) + ".png";


            //mvpWriteImage(const_cast<char*>(devPath.toStdString().c_str()),&Mvpimage);



            dev.imgPath = devPath;
            packages.push_back(dev);



       }
           //一组电表数据读码完  存图完 发送给数据库模块 等待存入数据表

           //调试 屏蔽信号
             //emit HalconDetecTotal(packages);
   }else{
       //没有检测到电表
   }

           //每个电表都进行分割


       } catch (...) {
            QMessageBox::about(NULL, QStringLiteral("错误"), QStringLiteral("没有识别到电表"));
       }



}






void CammerWidget::onRowDataChanged(int num, int gap)
{
    rowNum = num;
    rowGap = gap;
    qDebug()<<"data changed,row num:"<<num<<",row gap:"<<gap;

}

void CammerWidget::onColDataChanged(int num, int gap)
{
    colNum = num;
    colGap = gap;
    qDebug()<<"data changed,col num:"<<num<<",col gap:"<<gap;
}

void CammerWidget::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event)
    QTimer::singleShot(0,[this](){
        SetWindowExtents(qthalconwin->hv_WindowHandle,
                         0,0,
                         ui->widget->width()-1,
                         ui->widget->height()-1);

    });
}

// 显示线程
// display thread
void CammerWidget::display()
{
    while (!m_isExitDisplayThread)
    {
        CFrameInfo frameInfo;

        if (false == m_qDisplayFrameQueue.get(frameInfo))
        {
            Sleep(1);
            continue;
        }

        // 判断是否要显示。超过显示上限（30帧），就不做转码、显示处理
        // Judge whether to display. If the upper display limit (30 frames) is exceeded, transcoding and display processing will not be performed
        if (!isTimeToDisplay())
        {
            // 释放内存
            // release memory
            free(frameInfo.m_pImageBuf);
            continue;
        }

        // mono8格式可不做转码，直接显示，其他格式需要经过转码才能显示
        // mono8 format can be displayed directly without transcoding. Other formats can be displayed only after transcoding
        if (gvspPixelMono8 == frameInfo.m_ePixelType)
        {
            // 显示线程中发送显示信号，在主线程中显示图像
            // Send display signal in display thread and display image in main thread
            emit signalShowImage(frameInfo.m_pImageBuf, (int)frameInfo.m_nWidth, (int)frameInfo.m_nHeight, (uint64_t)frameInfo.m_ePixelType);
        }
        else
        {
            // 转码
            unsigned char* pRGBbuffer = NULL;
            int nRgbBufferSize = 0;
            nRgbBufferSize = frameInfo.m_nWidth * frameInfo.m_nHeight * 3;
            pRGBbuffer = (unsigned char*)malloc(nRgbBufferSize);
            if (pRGBbuffer == NULL)
            {
                // 释放内存
                // release memory
                free(frameInfo.m_pImageBuf);
                printf("RGBbuffer malloc failed.\n");
                continue;
            }

            IMV_PixelConvertParam stPixelConvertParam;
            stPixelConvertParam.nWidth = frameInfo.m_nWidth;
            stPixelConvertParam.nHeight = frameInfo.m_nHeight;
            stPixelConvertParam.ePixelFormat = frameInfo.m_ePixelType;
            stPixelConvertParam.pSrcData = frameInfo.m_pImageBuf;
            stPixelConvertParam.nSrcDataLen = frameInfo.m_nBufferSize;
            stPixelConvertParam.nPaddingX = frameInfo.m_nPaddingX;
            stPixelConvertParam.nPaddingY = frameInfo.m_nPaddingY;
            stPixelConvertParam.eBayerDemosaic = demosaicNearestNeighbor;
            stPixelConvertParam.eDstPixelFormat = gvspPixelRGB8;
            stPixelConvertParam.pDstBuf = pRGBbuffer;
            stPixelConvertParam.nDstBufSize = nRgbBufferSize;

            int ret = IMV_PixelConvert(m_devHandle, &stPixelConvertParam);
            if (IMV_OK != ret)
            {
                // 释放内存
                // release memory
                printf("image convert to RGB failed! ErrorCode[%d]\n", ret);
                free(frameInfo.m_pImageBuf);
                free(pRGBbuffer);
                continue;
            }

            // 释放内存
            // release memory
            free(frameInfo.m_pImageBuf);

            // 显示线程中发送显示信号，在主线程中显示图像
            // Send display signal in display thread and display image in main thread
            emit signalShowImage(pRGBbuffer, (int)stPixelConvertParam.nWidth, (int)stPixelConvertParam.nHeight, (uint64_t)stPixelConvertParam.eDstPixelFormat);
        }
    }
}


bool CammerWidget::isTimeToDisplay()
{
    m_mxTime.lock();

    // 不显示
    // don't display
    if (m_nDisplayInterval <= 0)
    {
        m_mxTime.unlock();
        return false;
    }

    // 第一帧必须显示
    // the frist frame must be displayed
    if (m_nFirstFrameTime == 0 || m_nLastFrameTime == 0)
    {
        m_nFirstFrameTime = m_elapsedTimer.nsecsElapsed();
        m_nLastFrameTime = m_nFirstFrameTime;

        m_mxTime.unlock();
        return true;
    }

    // 当前帧和上一帧的间隔如果大于显示间隔就显示
    // display if the interval between the current frame and the previous frame is greater than the display interval
    uint64_t nCurTimeTmp = m_elapsedTimer.nsecsElapsed();
    uint64_t nAcquisitionInterval = nCurTimeTmp - m_nLastFrameTime;
    if (nAcquisitionInterval > m_nDisplayInterval)
    {
        m_nLastFrameTime = nCurTimeTmp;
        m_mxTime.unlock();
        return true;
    }

    // 当前帧相对于第一帧的时间间隔
    // Time interval between the current frame and the first frame
    uint64_t nPre = (m_nLastFrameTime - m_nFirstFrameTime) % m_nDisplayInterval;
    if (nPre + nAcquisitionInterval > m_nDisplayInterval)
    {
        m_nLastFrameTime = nCurTimeTmp;
        m_mxTime.unlock();
        return true;
    }

    m_mxTime.unlock();
    return false;
}

// 设置显示频率
// set display frequency
void CammerWidget::setDisplayFPS(int nFPS)
{
    m_mxTime.lock();
    if (nFPS > 0)
    {
        m_nDisplayInterval = 1000 * 1000 * 1000.0 / nFPS;
    }
    else
    {
        m_nDisplayInterval = 0;
    }
    m_mxTime.unlock();
}

// 窗口关闭响应函数
// window close response function
void CammerWidget::closeEvent(QCloseEvent * event)
{
    Q_UNUSED(event);
    IMV_DestroyHandle(m_devHandle);
    m_devHandle = NULL;
}

// 状态栏统计信息 开始
// Status bar statistics begin
void CammerWidget::resetStatistic()
{
    QMutexLocker locker(&m_mxStatistic);
    m_nTotalFrameCount = 0;
    m_listFrameStatInfo.clear();
    m_bNeedUpdate = true;
}
QString CammerWidget::getStatistic()
{
    if (m_mxStatistic.tryLock(30))
    {
        if (m_bNeedUpdate)
        {
            updateStatistic();
        }

        m_mxStatistic.unlock();
        return m_strStatistic;
    }
    return "";
}
void CammerWidget::updateStatistic()
{
    size_t nFrameCount = m_listFrameStatInfo.size();
    QString strFPS = DEFAULT_ERROR_STRING;
    QString strSpeed = DEFAULT_ERROR_STRING;

    if (nFrameCount > 1)
    {
        quint64 nTotalSize = 0;
        FrameList::const_iterator it = m_listFrameStatInfo.begin();

        if (m_listFrameStatInfo.size() == 2)
        {
            nTotalSize = m_listFrameStatInfo.back().m_nFrameSize;
        }
        else
        {
            for (++it; it != m_listFrameStatInfo.end(); ++it)
            {
                nTotalSize += it->m_nFrameSize;
            }
        }

        const FrameStatInfo& first = m_listFrameStatInfo.front();
        const FrameStatInfo& last = m_listFrameStatInfo.back();

        qint64 nsecs = last.m_nPassTime - first.m_nPassTime;

        if (nsecs > 0)
        {
            double dFPS = (nFrameCount - 1) * ((double)1000000000.0 / nsecs);
            double dSpeed = nTotalSize * ((double)1000000000.0 / nsecs) / (1000.0) / (1000.0) * (8.0);
            strFPS = QString::number(dFPS, 'f', 2);
            strSpeed = QString::number(dSpeed, 'f', 2);
        }
    }

    m_strStatistic = QString("Stream: %1 images   %2 FPS   %3 Mbps")
        .arg(m_nTotalFrameCount)
        .arg(strFPS)
        .arg(strSpeed);
    m_bNeedUpdate = false;
}

void CammerWidget::recvNewFrame(quint32 frameSize)
{
    QMutexLocker locker(&m_mxStatistic);
    if (m_listFrameStatInfo.size() >= MAX_FRAME_STAT_NUM)
    {
        m_listFrameStatInfo.pop_front();
    }
    m_listFrameStatInfo.push_back(FrameStatInfo(frameSize, m_elapsedTimer.nsecsElapsed()));
    ++m_nTotalFrameCount;

    if (m_listFrameStatInfo.size() > MIN_LEFT_LIST_NUM)
    {
        FrameStatInfo infoFirst = m_listFrameStatInfo.front();
        FrameStatInfo infoLast = m_listFrameStatInfo.back();
        while (m_listFrameStatInfo.size() > MIN_LEFT_LIST_NUM && infoLast.m_nPassTime - infoFirst.m_nPassTime > MAX_STATISTIC_INTERVAL)
        {
            m_listFrameStatInfo.pop_front();
            infoFirst = m_listFrameStatInfo.front();
        }
    }

    m_bNeedUpdate = true;
}
// 状态栏统计信息 end
// Status bar statistics ending

void CammerWidget::on_pushButton_selectImage_clicked()
{
//   QString filePath = QFileDialog::getOpenFileName(nullptr, "Select Image", "", "Images (*.jpeg *.jpg *.bmp *.png)");
//   if(filePath.isEmpty()){
//      QMessageBox::information(nullptr, "failed", "没有检测到图片文件，请导入图片后再制作模型");
//      return;
//   }

//   CurrentImage = qthalconwin->readimage(filePath);
//   QImage img;
//   qDebug()<<"source img path:"<<filePath;
//   img.load(filePath);

//   if (!img.load(filePath)) {
//       qDebug() << "Failed to load image from" << filePath;

//   } else {
//       qDebug() << "Image loaded successfully!";
//   }
//   emit CameraImage(img);

    loadImageToRgbBuffer();

}

void CammerWidget::on_pushButton_gnerate_clicked()
{
    HObject  ho_codeObject, ho_Rectangle;
       HObject  ho_ObjectSelected, ho_ImageReduced, ho_ImagePart;
       HObject  ho_SymbolRegions;

       // Local control variables
       HTuple  hv_Local_code, hv_Asset_code, hv_Other_code;
       HTuple  hv_PreprocessParamFileName, hv_RetrainedModelFileName;
       HTuple  hv_BatchSizeInference, hv_MinConfidence, hv_MaxOverlap;
       HTuple  hv_MaxOverlapClassAgnostic;
       HTuple  hv_ImageFiles, hv_Index, hv_Width;
       HTuple  hv_Height, hv_DLSampleBatch, hv_DLResultBatch, hv_zoomX;
       HTuple  hv_zoomY, hv_row1, hv_col1, hv_row2, hv_col2, hv_Number;
       HTuple  hv_Index1, hv_DecodedDataStrings, hv_BarCodeResults;
       HTuple  hv_Length, hv_Length1, hv_Index2;
       //MvpImage MI;
        packages.clear();

       try {

           HObject ho_Rectangle= m_loc_1->codejiance(CurrentImage);
           qDebug()<<"codejiance success";
           CountObj(ho_Rectangle, &hv_Number);
           qthalconwin->devDisplay(ho_Rectangle);

       if(hv_Number.I()!=0)
        {
               HTuple end_val66 = hv_Number;
               HTuple step_val66 = 1;

           for (hv_Index1=1; hv_Index1.Continue(end_val66, step_val66); hv_Index1 += step_val66)
           {



             SelectObj(ho_Rectangle, &ho_ObjectSelected, hv_Index1);
             ReduceDomain(CurrentImage, ho_ObjectSelected, &ho_ImageReduced);
             CropDomain(ho_ImageReduced, &ho_ImagePart);


             QImage QI = HObject2QImage(ho_ImagePart);

             QimageToMvpimage(QI,Mvpimage, false);
             MvpBcProcessParam bcProcessParam;
             bcProcessParam.img = &Mvpimage;//MI图像为深拷贝需要使用后手动释放
             bcProcessParam.roi = NULL;
             MvpBcProcessResult result;

             DevInfo dev;
              //获取结果
              mvpBcProcess(MvpHandle, &bcProcessParam, &result);
                 int num=result.nBarCode;
                 qDebug()<<"bar code num:"<<num;
                for (int i=0;i<num;i++) {
                     qDebug()<<"list of code:"<<"list index:"<<i<<",code:"<<QString(result.pBarCode[i].code);
                     QString code = QString(result.pBarCode[i].code);
                     if(code.size()>20){
                        dev.devCode_Unique = code;
                        dev.devCode_Assert = code;
                        //qDebug()<<"24 length code:"<<code;
                     }
                     if(10 < code.size() && (20 > code.size())){

                        dev.devCode_Local = code;
                        //qDebug()<<"13 length code:"<<code;
                        if(dev.devCode_Unique.isEmpty()){
                            dev.devCode_Unique = code;
                        }
                     }
                };

             //结果输出
             //qDebug()<<"mvpBcProcess result:"<<QString(result.pBarCode->code);
             //TODO:文件架创建 文件名生成  存图
            QString devPath = "../DevIMG/" + QString(result.pBarCode->code) + ".png";

            mvpWriteImage(const_cast<char*>(devPath.toStdString().c_str()),&Mvpimage);

            //写入电表编号 和电表存图路径到数据库
            //DevInfo dev;
            dev.devCode_Unique = QString(result.pBarCode->code);
            dev.imgPath = devPath;
            packages.push_back(dev);
            //qDebug()<<"packages devlist size:"<<packages.size();


       }
           //一组电表数据读码完  存图完 发送给数据库模块 等待存入数据表
             emit HalconDetecTotal(packages);
   }else{
       //没有检测到电表
   }

           //每个电表都进行分割


       } catch (...) {
            QMessageBox::about(NULL, QStringLiteral("错误"), QStringLiteral("没有电表"));
       }

}


void CammerWidget::on_btn_getCameraList_clicked()
{
     initCameraList();

}

void CammerWidget::on_btn_openCamera_clicked()
{

    if(!CameraOpen()){
        qDebug()<<"open camera failed!";
        return;
    }
    ui->comboBox_camerlist->setEnabled(false);
    ui->btn_openCamera->setEnabled(false);
    ui->btn_closeCamera->setEnabled(true);
    ui->btn_startGrab->setEnabled(true);
    ui->btn_stopGrab->setEnabled(false);
}

void CammerWidget::on_btn_softTrigger_clicked()
{
    CameraChangeTrig(CammerWidget::ETrigType::trigSoftware);
}

void CammerWidget::on_btn_startGrab_clicked()
{
    CameraStart();
    ui->btn_startGrab->setEnabled(false);
    ui->btn_stopGrab->setEnabled(true);
    ui->comboBox_camerlist->setEnabled(true);
}

void CammerWidget::on_btn_stopGrab_clicked()
{
    CameraStop();
    ui->btn_startGrab->setEnabled(true);
    ui->btn_stopGrab->setEnabled(false);
}

void CammerWidget::on_btn_closeCamera_clicked()
{
    on_btn_stopGrab_clicked();
    CameraClose();
    ui->comboBox_camerlist->setEnabled(true);
    ui->btn_openCamera->setEnabled(true);
    ui->btn_closeCamera->setEnabled(false);
    ui->btn_startGrab->setEnabled(false);
    ui->btn_stopGrab->setEnabled(false);
}

void CammerWidget::on_btn_softTrigger_excute_clicked()
{
    ExecuteSoftTrig();
}

void CammerWidget::on_comboBox_camerlist_currentIndexChanged(int index)
{
    SetCamera(m_deviceInfoList.pDevInfo[index].cameraKey);
}

void CammerWidget::onHalconDetectNow(const QString& boxCode)
{
    QLOG_DEBUG()<<"onHalconDetectNow";


       HObject  ho_codeObject, ho_Rectangle;
       HObject  ho_ObjectSelected, ho_ImageReduced, ho_ImagePart;
       HObject  ho_SymbolRegions;

       // Local control variables
       HTuple  hv_Local_code, hv_Asset_code, hv_Other_code;
       HTuple  hv_PreprocessParamFileName, hv_RetrainedModelFileName;
       HTuple  hv_BatchSizeInference, hv_MinConfidence, hv_MaxOverlap;
       HTuple  hv_MaxOverlapClassAgnostic;
       HTuple  hv_ImageFiles, hv_Index, hv_Width;
       HTuple  hv_Height, hv_DLSampleBatch, hv_DLResultBatch, hv_zoomX;
       HTuple  hv_zoomY, hv_row1, hv_col1, hv_row2, hv_col2, hv_Number;
       HTuple  hv_Index1, hv_DecodedDataStrings, hv_BarCodeResults;
       HTuple  hv_Length, hv_Length1, hv_Index2;
       //MvpImage MI;
        packages.clear();

        QImage QI = HObject2QImage(CurrentImage);

        QimageToMvpimage(QI,Mvpimage, false);
        QString devPath = "../BoxIMG/" + boxCode + ".png";
        QLOG_DEBUG()<<"box image path:"<<devPath;
        mvpWriteImage(const_cast<char*>(devPath.toStdString().c_str()),&Mvpimage);

       try {

           HObject ho_Rectangle= m_loc_1->codejiance(CurrentImage);
           QLOG_DEBUG()<<"codejiance success";
           CountObj(ho_Rectangle, &hv_Number);

        int numCnt = 1;
        QStringList codeList;
       if(hv_Number.I()!=0)
        {
           qthalconwin->devDisplay(ho_Rectangle);
               HTuple end_val66 = hv_Number;
               HTuple step_val66 = 1;

           for (hv_Index1=1; hv_Index1.Continue(end_val66, step_val66); hv_Index1 += step_val66)
           {



             SelectObj(ho_Rectangle, &ho_ObjectSelected, hv_Index1);
             ReduceDomain(CurrentImage, ho_ObjectSelected, &ho_ImageReduced);
             CropDomain(ho_ImageReduced, &ho_ImagePart);


             QImage QI = HObject2QImage(ho_ImagePart);

             QimageToMvpimage(QI,Mvpimage, false);
             MvpBcProcessParam bcProcessParam;
             bcProcessParam.img = &Mvpimage;//MI图像为深拷贝需要使用后手动释放
             bcProcessParam.roi = NULL;
             MvpBcProcessResult result;

             DevInfo dev;
              //获取结果

              mvpBcProcess(MvpHandle, &bcProcessParam, &result);
                 int num=result.nBarCode;
                 QString code;
                for (int i=0;i<num;i++) {
                     //qDebug()<<"list index:"<<i<<",code:"<<QString(result.pBarCode[i].code);
                     code = QString(result.pBarCode[i].code);
                        //dataList.append(qMakePair(code,time));


                     if(code.size()>20){
                        dev.devCode_Unique = code;
                        dev.devCode_Assert = code;
                        QLOG_DEBUG()<<"24 length code:"<<code;
                     }else{
                         QLOG_DEBUG()<<"length code:"<<code.size();
                         dev.devCode_Local = code;
                         if(dev.devCode_Unique.isEmpty()){
                             dev.devCode_Unique = code;
                         };
                     }
//                     if(10 < code.size() && (20 > code.size())){

//                        dev.devCode_Local = code;
//                        QLOG_DEBUG()<<"13 length code:"<<code;
//                        if(dev.devCode_Unique.isEmpty()){
//                            dev.devCode_Unique = code;
//                        }
//                     }
                };
//                xlsx.write("A" + QString::number(nextRow), code);  // 编号
//                xlsx.write("B" + QString::number(nextRow), time);  //
                //qDebug()<<"write code :"<<code;
                //codeList.append(code);
             //结果输出
             //qDebug()<<"mvpBcProcess result:"<<QString(result.pBarCode->code);
             //TODO:文件架创建 文件名生成  存图
            QString codeStr = QString(result.pBarCode->code);

            if(codeStr.size() < 1){
                codeStr = QString("known%1").arg(numCnt++);
            }
            QString devPath = "../DevIMG/" + codeStr + ".png";
            if(result.pBarCode->code)
            QLOG_DEBUG()<<"dev img path:"<<devPath;
            mvpWriteImage(const_cast<char*>(devPath.toStdString().c_str()),&Mvpimage);

            //写入电表编号 和电表存图路径到数据库
            //DevInfo dev;
            dev.devCode_Unique = QString(result.pBarCode->code);
            dev.imgPath = devPath;
            packages.push_back(dev);
            QLOG_DEBUG()<<"packages devlist size:"<<packages.size();


       }
           //一组电表数据读码完  存图完 发送给数据库模块 等待存入数据表
             //emit HalconDetecTotal(packages);
             //emit devSize(packages.size());
//           QString path = QDir::currentPath() + "/output.xlsx";
//           writeExcel(path,dataList);
//           for(int i = 0; i < codeList.size(); ++i){
//               xlsx.write("A" + QString::number(lastRow + 1 + i), codeList[i]);
//                  xlsx.write("B" + QString::number(lastRow + 1 + i), time);
//           }
//            xlsx.saveAs(path);
   }else{
       //没有检测到电表
   }

           //每个电表都进行分割


       } catch (...) {
            QMessageBox::about(NULL, QStringLiteral("错误"), QStringLiteral("没有电表"));
       }
}


