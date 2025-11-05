#include "hik_controller.h"


//void hik_Controller::hikImageResult(cv::Mat image)
//{
//    QImage sourceimage_;
//    mat2QImage(image,sourceimage_);
//}

//void hik_Controller::mat2QImage(const Mat &mat, QImage &image)
//{
//    IplImage  iplImage = cvIplImage(mat);
//    uchar *qImageBuffer = NULL;
//    int width = iplImage.width;

//    int widthStep = iplImage.widthStep;
//    int height = iplImage.height;
//    qImageBuffer = (uchar *) malloc(width*height*sizeof(uchar));
//    uchar *QImagePtr = qImageBuffer;
//    const uchar *iplImagePtr = (const uchar *)iplImage.imageData;
//    for (int y = 0; y < height; y++)
//    {
//        // Copy line by line
//        memcpy(QImagePtr, iplImagePtr, width);
//        QImagePtr += width;
//        iplImagePtr += widthStep;
//    }
//    QVector<QRgb> colorTable;
//    for (int i = 0; i < 256; i++)
//    {
//        colorTable.push_back(qRgb(i, i, i));
//    }

//    QImage resultimage_(qImageBuffer, width, height, QImage::Format_Indexed8);
//    resultimage_.setColorTable(colorTable);
//    image = resultimage_.copy();
//    delete qImageBuffer;
//}
