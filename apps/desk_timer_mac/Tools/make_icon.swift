// Dessine l'icône de l'app (1024 × 1024) : le cadran du minuteur, sa couronne de la journée.
//   swift Tools/make_icon.swift sortie.png
import AppKit

let size: CGFloat = 1024
let out = CommandLine.arguments.count > 1 ? CommandLine.arguments[1] : "icon.png"
let image = NSImage(size: NSSize(width: size, height: size))
image.lockFocus()
let ctx = NSGraphicsContext.current!.cgContext

func rgb(_ hex: UInt32, _ a: CGFloat = 1) -> CGColor {
    CGColor(red: CGFloat(hex >> 16 & 255) / 255, green: CGFloat(hex >> 8 & 255) / 255, blue: CGFloat(hex & 255) / 255, alpha: a)
}

// Fond : carré arrondi de la grille des icônes macOS (824 px), dégradé sombre.
let inset: CGFloat = 100
let rect = CGRect(x: inset, y: inset, width: size - 2 * inset, height: size - 2 * inset)
let squircle = CGPath(roundedRect: rect, cornerWidth: 185, cornerHeight: 185, transform: nil)
ctx.saveGState()
ctx.setShadow(offset: CGSize(width: 0, height: -12), blur: 28, color: rgb(0x000000, 0.35))
ctx.addPath(squircle)
ctx.setFillColor(rgb(0x16181c))
ctx.fillPath()
ctx.restoreGState()
ctx.saveGState()
ctx.addPath(squircle)
ctx.clip()
let gradient = CGGradient(colorsSpace: nil, colors: [rgb(0x2c3036), rgb(0x0c0d10)] as CFArray, locations: [0, 1])!
ctx.drawLinearGradient(gradient, start: CGPoint(x: 0, y: size), end: CGPoint(x: 0, y: 0), options: [])
ctx.restoreGState()

// Écran noir et couronne : 24 demi-heures, réunions en jaune, focus en violet.
let c = CGPoint(x: size / 2, y: size / 2)
ctx.setFillColor(rgb(0x000000))
ctx.fillEllipse(in: CGRect(x: c.x - 330, y: c.y - 330, width: 660, height: 660))
let colors: [Int: UInt32] = [2: 0x9c8cf2, 3: 0x9c8cf2, 6: 0xf5a524, 7: 0xf5a524, 12: 0xf5a524, 15: 0x9c8cf2, 16: 0x9c8cf2, 17: 0x9c8cf2]
for i in 0..<24 {
    // Angle façon cadran : 8 h en bas à gauche, sens horaire.
    let hour = (8 + Double(i) / 2).truncatingRemainder(dividingBy: 12)
    let a0 = CGFloat(hour / 12 * 2 * .pi) + 0.035, a1 = CGFloat((hour + 0.5) / 12 * 2 * .pi) - 0.035
    let path = CGMutablePath()
    // Repère écran : 0 en haut, sens horaire → angles Core Graphics (0 à droite, sens trigonométrique).
    path.addArc(center: c, radius: 270, startAngle: .pi / 2 - a0, endAngle: .pi / 2 - a1, clockwise: true)
    ctx.addPath(path)
    ctx.setLineWidth(64)
    ctx.setStrokeColor(rgb(colors[i] ?? 0x2a2d32))
    ctx.strokePath()
}
// Repère de l'heure en cours, blanc.
let now = CGFloat((10.4 / 12) * 2 * .pi)
ctx.setStrokeColor(rgb(0xf2f1ec))
ctx.setLineWidth(18)
ctx.setLineCap(.round)
ctx.move(to: CGPoint(x: c.x + sin(now) * 225, y: c.y + cos(now) * 225))
ctx.addLine(to: CGPoint(x: c.x + sin(now) * 315, y: c.y + cos(now) * 315))
ctx.strokePath()
// Secteur violet au centre : le minuteur.
ctx.setFillColor(rgb(0x9c8cf2))
ctx.move(to: c)
ctx.addArc(center: c, radius: 150, startAngle: .pi / 2, endAngle: .pi / 2 + 2.2, clockwise: false)
ctx.closePath()
ctx.fillPath()
ctx.setStrokeColor(rgb(0x3a3d42))
ctx.setLineWidth(6)
ctx.strokeEllipse(in: CGRect(x: c.x - 150, y: c.y - 150, width: 300, height: 300))

image.unlockFocus()
let png = NSBitmapImageRep(data: image.tiffRepresentation!)!.representation(using: .png, properties: [:])!
try! png.write(to: URL(fileURLWithPath: out))
