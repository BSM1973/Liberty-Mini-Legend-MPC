import Foundation
import CoreGraphics
import ImageIO
import UniformTypeIdentifiers

// Reproducible provisional beta artwork, not the official Liberty logo.
// Opaque sRGB 1024x1024, with unrounded outer corners for iOS masking.
let size=1024
let space=CGColorSpace(name:CGColorSpace.sRGB)!
guard let c=CGContext(data:nil,width:size,height:size,bitsPerComponent:8,
    bytesPerRow:size*4,space:space,bitmapInfo:CGImageAlphaInfo.noneSkipLast.rawValue)
else { fatalError("Cannot create icon context") }
func rgb(_ r:CGFloat,_ g:CGFloat,_ b:CGFloat)->CGColor {
    CGColor(red:r,green:g,blue:b,alpha:1)
}
func rect(_ x:CGFloat,_ y:CGFloat,_ w:CGFloat,_ h:CGFloat,_ color:CGColor) {
    c.setFillColor(color);c.fill(CGRect(x:x,y:y,width:w,height:h))
}
func circle(_ x:CGFloat,_ y:CGFloat,_ d:CGFloat,_ color:CGColor) {
    c.setFillColor(color);c.fillEllipse(in:CGRect(x:x-d/2,y:y-d/2,width:d,height:d))
}
let amber=rgb(0.98,0.70,0.32), ivory=rgb(0.94,0.91,0.83), dark=rgb(0.07,0.07,0.08)
rect(0,0,1024,1024,rgb(0.11,0.10,0.10))
rect(55,100,914,824,rgb(0.24,0.13,0.07))
rect(85,125,854,774,rgb(0.16,0.15,0.15))
rect(116,450,792,415,dark)
rect(116,846,792,11,amber)
rect(116,460,792,8,rgb(0.32,0.30,0.27))
for j in 0..<3 {
    let x=CGFloat(280+j*232)
    circle(x,655,190,rgb(0.29,0.28,0.26))
    circle(x,655,174,dark)
    for k in 0..<11 {
        let a=(-135.0+Double(k)*27.0)*Double.pi/180
        let cx=x+CGFloat(sin(a))*78,cy=655+CGFloat(cos(a))*78
        circle(cx,cy,7,ivory)
    }
    circle(x,655,125,rgb(0.29,0.28,0.27))
    circle(x,655,109,rgb(0.12,0.12,0.13))
    c.saveGState()
    c.translateBy(x:x,y:655);c.rotate(by:CGFloat(j-1)*0.7)
    rect(-5,17,10,35,amber);c.restoreGState()
    rect(x-70,510,140,6,amber)
}
for j in 0..<7 {
    rect(120+CGFloat(j)*112,168,108,255,ivory)
}
for j in [1,2,4,5,6] {
    rect(120+CGFloat(j)*112-34,284,68,139,dark)
}
rect(120,147,780,9,amber)
guard let image=c.makeImage() else { fatalError("Cannot render icon") }
guard CommandLine.arguments.count==2 else { fatalError("Specify output PNG path") }
let target=URL(fileURLWithPath:CommandLine.arguments[1])
guard let out=CGImageDestinationCreateWithURL(target as CFURL,UTType.png.identifier as CFString,1,nil)
else { fatalError("Cannot create PNG") }
CGImageDestinationAddImage(out,image,nil)
guard CGImageDestinationFinalize(out) else { fatalError("Cannot save icon") }
print("Generated provisional Mini Legend beta icon: 1024x1024 opaque sRGB")
