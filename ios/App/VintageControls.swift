import SwiftUI

enum VintageTheme {
    static let amber = Color(red:0.97,green:0.72,blue:0.34)
    static let ivory = Color(red:0.93,green:0.90,blue:0.81)
    static let metal = LinearGradient(colors:[Color(white:0.19),Color(white:0.085),Color(white:0.12)],startPoint:.topLeading,endPoint:.bottomTrailing)
    static let wood = LinearGradient(colors:[Color(red:0.37,green:0.19,blue:0.09),Color(red:0.15,green:0.065,blue:0.025),Color(red:0.43,green:0.23,blue:0.11)],startPoint:.leading,endPoint:.trailing)
}
struct VintagePanel: ViewModifier {
    func body(content: Content) -> some View {
        content.padding(10)
            .background(VintageTheme.metal,in:RoundedRectangle(cornerRadius:7))
            .overlay(RoundedRectangle(cornerRadius:7).stroke(Color(white:0.31),lineWidth:1))
    }
}
extension View { func vintagePanel() -> some View { modifier(VintagePanel()) } }

struct VintageKnob: View {
    let name: String
    @Binding var value: Double
    var editingChanged: (Bool)->Void = { _ in }
    var displayValue: ((Double)->String)? = nil
    @State private var origin: Double?
    private var normalized: Double { min(1,max(0,value.isFinite ? value : 0)) }
    private func adjust(_ next: Double) { value=min(1,max(0,next)) }
    private var readout: String {
        displayValue?(normalized) ?? String(format:"%03d %%",Int((normalized*100).rounded()))
    }
    var body: some View {
        VStack(spacing:4) {
            ZStack {
                Circle().fill(Color.black.opacity(0.78)).frame(width:82,height:82)
                ForEach(0..<11,id:\.self) { i in
                    Capsule().fill(i%5==0 ? VintageTheme.ivory:Color(white:0.48))
                        .frame(width:i%5==0 ? 2:1,height:i%5==0 ? 7:4)
                        .offset(y:-37).rotationEffect(.degrees(-135+Double(i)*27))
                }
                Circle().fill(LinearGradient(colors:[Color(white:0.32),Color(white:0.07),Color(white:0.16)],startPoint:.topLeading,endPoint:.bottomTrailing))
                    .overlay(Circle().strokeBorder(Color(white:0.42),lineWidth:1))
                    .shadow(color:.black.opacity(0.6),radius:3,y:3)
                    .frame(width:59,height:59)
                ForEach(0..<20,id:\.self) { i in
                    Capsule().fill(Color(white:0.38).opacity(0.65)).frame(width:1.5,height:4)
                        .offset(y:-26).rotationEffect(.degrees(Double(i)*18))
                }
                Circle().fill(RadialGradient(colors:[Color(white:0.26),Color(white:0.11)],center:.topLeading,startRadius:1,endRadius:30))
                    .frame(width:45,height:45)
                Capsule().fill(VintageTheme.amber).frame(width:3,height:18).offset(y:-17)
                    .rotationEffect(.degrees(-135+normalized*270))
            }.frame(width:90,height:90)
             .contentShape(Rectangle())
             .highPriorityGesture(DragGesture(minimumDistance:3)
                .onChanged { gesture in
                    if origin == nil { origin=normalized;editingChanged(true) }
                    adjust((origin ?? normalized) + Double(-gesture.translation.height + gesture.translation.width*0.25)/180)
                }
                .onEnded { _ in origin=nil;editingChanged(false) })
            Text(readout).lineLimit(1).minimumScaleFactor(0.65)
                .font(.system(.caption,design:.monospaced).weight(.medium))
                .foregroundStyle(VintageTheme.amber)
        }.onDisappear { if origin != nil { origin=nil;editingChanged(false) } }
         .accessibilityElement(children:.ignore)
         .accessibilityLabel(name)
         .accessibilityValue(readout)
         .accessibilityAdjustableAction { direction in
            switch direction {
            case .increment: adjust(normalized+0.01)
            case .decrement: adjust(normalized-0.01)
            @unknown default: break
            }
         }
    }
}

struct VintageModuleTitle: View {
    let name: String
    var body: some View {
        HStack(spacing:8) {
            Circle().fill(Color(white:0.35)).frame(width:5,height:5)
            Rectangle().fill(Color(white:0.37)).frame(height:1)
            Text(name).font(.system(.caption,design:.monospaced).weight(.bold)).foregroundStyle(VintageTheme.ivory)
                .fixedSize(horizontal:false,vertical:true)
            Rectangle().fill(Color(white:0.37)).frame(height:1)
            Circle().fill(Color(white:0.35)).frame(width:5,height:5)
        }.padding(.vertical,4)
    }
}
struct VintageStatusLight: View {
    let on: Bool
    var body: some View {
        Circle().fill(on ? VintageTheme.amber:Color(white:0.20))
            .overlay(Circle().stroke(Color(white:0.4),lineWidth:1))
            .shadow(color:on ? VintageTheme.amber.opacity(0.55):.clear,radius:5)
            .frame(width:10,height:10).accessibilityHidden(true)
    }
}
