// Dessine l'illustration du README : le minuteur posé sur un bureau, à côté d'un Mac qui affiche
// l'agenda du jour. L'écran du minuteur est une vraie copie d'écran du simulateur.
//   swift tools/desk_timer_scene.swift docs/desk_timer/en/watch.png docs/desk_timer/en/scene.png
// Appelé pour chaque langue par scripts/desk-timer-screenshots.sh.
import AppKit

let args = CommandLine.arguments
guard args.count > 2, let screenImage = NSImage(contentsOfFile: args[1])?
    .cgImage(forProposedRect: nil, context: nil, hints: nil) else {
    FileHandle.standardError.write("usage : swift desk_timer_scene.swift cadran.png sortie.png\n".data(using: .utf8)!)
    exit(1)
}

let W = 1600, H = 900
let ctx = CGContext(data: nil, width: W, height: H, bitsPerComponent: 8, bytesPerRow: 0,
                    space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
// Repère en haut à gauche, comme une page.
ctx.translateBy(x: 0, y: CGFloat(H))
ctx.scaleBy(x: 1, y: -1)

func rgb(_ hex: UInt32, _ a: CGFloat = 1) -> CGColor {
    CGColor(red: CGFloat(hex >> 16 & 255) / 255, green: CGFloat(hex >> 8 & 255) / 255, blue: CGFloat(hex & 255) / 255, alpha: a)
}
func fill(_ path: CGPath, _ c: CGColor) { ctx.addPath(path); ctx.setFillColor(c); ctx.fillPath() }
func rounded(_ r: CGRect, _ radius: CGFloat) -> CGPath { CGPath(roundedRect: r, cornerWidth: radius, cornerHeight: radius, transform: nil) }
func vGradient(_ r: CGRect, _ top: UInt32, _ bottom: UInt32, clip: CGPath? = nil) {
    ctx.saveGState()
    ctx.addPath(clip ?? CGPath(rect: r, transform: nil))
    ctx.clip()
    let g = CGGradient(colorsSpace: nil, colors: [rgb(top), rgb(bottom)] as CFArray, locations: [0, 1])!
    ctx.drawLinearGradient(g, start: CGPoint(x: r.midX, y: r.minY), end: CGPoint(x: r.midX, y: r.maxY), options: [])
    ctx.restoreGState()
}
func shadow(_ blur: CGFloat, _ dy: CGFloat, _ alpha: CGFloat, _ body: () -> Void) {
    ctx.saveGState()
    ctx.setShadow(offset: CGSize(width: 0, height: -dy), blur: blur, color: rgb(0x000000, alpha))
    body()
    ctx.restoreGState()
}

// --- Mur et bureau ----------------------------------------------------------------------------
let deskTop: CGFloat = 600
vGradient(CGRect(x: 0, y: 0, width: W, height: Int(deskTop)), 0xe9e4dc, 0xd8d1c6)
// Lumière douce de la fenêtre, à gauche.
ctx.saveGState()
let glow = CGGradient(colorsSpace: nil, colors: [rgb(0xfff6e6, 0.75), rgb(0xfff6e6, 0)] as CFArray, locations: [0, 1])!
ctx.drawRadialGradient(glow, startCenter: CGPoint(x: 220, y: 160), startRadius: 0, endCenter: CGPoint(x: 220, y: 160), endRadius: 700, options: [])
ctx.restoreGState()
vGradient(CGRect(x: 0, y: Int(deskTop), width: W, height: H - Int(deskTop)), 0xc49a6c, 0xa97e52)
fill(CGPath(rect: CGRect(x: 0, y: deskTop, width: CGFloat(W), height: 6), transform: nil), rgb(0xd9b285))
// Veinage léger du bois.
ctx.setStrokeColor(rgb(0x8a6440, 0.12))
ctx.setLineWidth(2)
for i in 0..<9 {
    let y = deskTop + 30 + CGFloat(i) * 32
    ctx.move(to: CGPoint(x: 0, y: y))
    ctx.addCurve(to: CGPoint(x: CGFloat(W), y: y + 8), control1: CGPoint(x: 500, y: y - 10), control2: CGPoint(x: 1100, y: y + 18))
    ctx.strokePath()
}

// --- Plante, au fond à droite ----------------------------------------------------------------
let pot = CGRect(x: 1420, y: 470, width: 110, height: 130)
for (i, a) in [-0.9, -0.5, -0.15, 0.2, 0.55, 0.95].enumerated() {
    let base = CGPoint(x: pot.midX, y: pot.minY + 6)
    let len: CGFloat = 170 + CGFloat(i % 3) * 30
    let tip = CGPoint(x: base.x + CGFloat(sin(a)) * len, y: base.y - CGFloat(cos(a)) * len)
    let leaf = CGMutablePath()
    leaf.move(to: base)
    leaf.addQuadCurve(to: tip, control: CGPoint(x: base.x + CGFloat(sin(a - 0.35)) * len * 0.7, y: base.y - CGFloat(cos(a - 0.35)) * len * 0.7))
    leaf.addQuadCurve(to: base, control: CGPoint(x: base.x + CGFloat(sin(a + 0.35)) * len * 0.7, y: base.y - CGFloat(cos(a + 0.35)) * len * 0.7))
    fill(leaf, rgb(i % 2 == 0 ? 0x5f8a5a : 0x4c7649))
}
shadow(18, 8, 0.18) { fill(rounded(pot, 14), rgb(0xf1ede6)) }
fill(CGPath(rect: CGRect(x: pot.minX, y: pot.minY, width: pot.width, height: 14), transform: nil), rgb(0xe2ddd4))

// --- Portable avec l'agenda du jour ------------------------------------------------------------
let lid = CGRect(x: 170, y: 200, width: 760, height: 470)
shadow(40, 20, 0.28) { fill(rounded(lid, 26), rgb(0x2b2d31)) }
let display = lid.insetBy(dx: 18, dy: 18)
fill(rounded(display, 12), rgb(0xfbfbfa))
// Barre des menus, avec l'icône ronde de Desk Timer.
fill(CGPath(rect: CGRect(x: display.minX, y: display.minY, width: display.width, height: 26), transform: nil), rgb(0xeeeeec))
ctx.saveGState()
ctx.addPath(rounded(display, 12)); ctx.clip()
fill(CGPath(rect: CGRect(x: display.minX, y: display.minY, width: display.width, height: 26), transform: nil), rgb(0xeeeeec))
ctx.restoreGState()
let icon = CGPoint(x: display.maxX - 120, y: display.minY + 13)
fill(CGPath(ellipseIn: CGRect(x: icon.x - 8, y: icon.y - 8, width: 16, height: 16), transform: nil), rgb(0x1b1c1f))
ctx.setStrokeColor(rgb(0xf5a524)); ctx.setLineWidth(3)
ctx.addArc(center: icon, radius: 5, startAngle: -.pi / 2, endAngle: .pi / 3, clockwise: false); ctx.strokePath()
fill(rounded(CGRect(x: display.maxX - 90, y: display.minY + 9, width: 60, height: 8), 4), rgb(0xc9c9c6))
// Agenda de 9 h à 18 h, avec les rendez-vous du cadran : 11 h – 12 h et 16 h 30.
let cal = CGRect(x: display.minX + 30, y: display.minY + 60, width: display.width - 60, height: display.height - 80)
fill(rounded(CGRect(x: cal.minX, y: cal.minY - 22, width: 150, height: 14), 7), rgb(0x2b2d31, 0.85))
let hours = 9
let rowH = cal.height / CGFloat(hours)
ctx.setStrokeColor(rgb(0xe3e3e0)); ctx.setLineWidth(1.5)
for i in 0...hours {
    let y = cal.minY + CGFloat(i) * rowH
    ctx.move(to: CGPoint(x: cal.minX + 60, y: y)); ctx.addLine(to: CGPoint(x: cal.maxX, y: y)); ctx.strokePath()
    if i < hours { fill(rounded(CGRect(x: cal.minX, y: y - 5, width: 34, height: 10), 5), rgb(0xb5b5b1)) }
}
for (from, to, title) in [(2.0, 3.0, 120.0), (7.5, 8.0, 90.0)] {
    let r = CGRect(x: cal.minX + 70, y: cal.minY + CGFloat(from) * rowH + 2, width: cal.width - 80, height: CGFloat(to - from) * rowH - 4)
    fill(rounded(r, 8), rgb(0xfbe3b4))
    fill(rounded(CGRect(x: r.minX, y: r.minY, width: 6, height: r.height), 3), rgb(0xf5a524))
    fill(rounded(CGRect(x: r.minX + 18, y: r.minY + min(12, (r.height - 10) / 2), width: CGFloat(title), height: 10), 5), rgb(0xb8781a, 0.75))
}
// Socle du portable.
let base = CGMutablePath()
base.move(to: CGPoint(x: lid.minX - 60, y: lid.maxY))
base.addLine(to: CGPoint(x: lid.maxX + 60, y: lid.maxY))
base.addLine(to: CGPoint(x: lid.maxX + 40, y: lid.maxY + 22))
base.addLine(to: CGPoint(x: lid.minX - 40, y: lid.maxY + 22))
base.closeSubpath()
shadow(30, 14, 0.3) { fill(base, rgb(0xb9bcc1)) }
fill(rounded(CGRect(x: lid.midX - 70, y: lid.maxY, width: 140, height: 8), 4), rgb(0x9da0a6))

// --- Le minuteur : carte ronde sur un petit support, câble USB vers le haut ------------------
let center = CGPoint(x: 1185, y: 420)
let screenR: CGFloat = 165
let bodyR = screenR + 22
// Câble USB-C : sort du haut de la carte, fait une boucle et redescend derrière elle.
ctx.saveGState()
ctx.setStrokeColor(rgb(0xf3f1ec)); ctx.setLineWidth(11); ctx.setLineCap(.round)
ctx.move(to: CGPoint(x: center.x, y: center.y - bodyR - 18))
ctx.addCurve(to: CGPoint(x: center.x + 110, y: center.y),
             control1: CGPoint(x: center.x + 5, y: center.y - bodyR - 110),
             control2: CGPoint(x: center.x + 150, y: center.y - bodyR - 80))
ctx.strokePath()
ctx.restoreGState()
fill(rounded(CGRect(x: center.x - 13, y: center.y - bodyR - 30, width: 26, height: 34), 6), rgb(0xd7d4cf))
// Support en bois clair, incliné vers l'arrière.
let stand = CGMutablePath()
stand.move(to: CGPoint(x: center.x - 120, y: deskTop + 40))
stand.addLine(to: CGPoint(x: center.x + 120, y: deskTop + 40))
stand.addLine(to: CGPoint(x: center.x + 80, y: center.y + bodyR - 40))
stand.addLine(to: CGPoint(x: center.x - 80, y: center.y + bodyR - 40))
stand.closeSubpath()
shadow(26, 14, 0.3) { fill(stand, rgb(0xe8d6bd)) }
fill(rounded(CGRect(x: center.x - 120, y: deskTop + 32, width: 240, height: 12), 6), rgb(0xd6c1a3))
// Boîtier noir et liseré métallique.
shadow(36, 18, 0.4) { fill(CGPath(ellipseIn: CGRect(x: center.x - bodyR, y: center.y - bodyR, width: bodyR * 2, height: bodyR * 2), transform: nil), rgb(0x16171a)) }
ctx.setStrokeColor(rgb(0x5b5e64)); ctx.setLineWidth(3)
ctx.strokeEllipse(in: CGRect(x: center.x - bodyR + 2, y: center.y - bodyR + 2, width: bodyR * 2 - 4, height: bodyR * 2 - 4))
// Bouton Key1 sur la tranche droite.
fill(rounded(CGRect(x: center.x + bodyR - 2, y: center.y - 30, width: 8, height: 34), 3), rgb(0x2b2d31))
// Écran : la copie d'écran du simulateur, rognée en disque. L'image est dessinée dans le repère
// d'origine de Core Graphics pour ne pas être retournée.
let screenRect = CGRect(x: center.x - screenR, y: center.y - screenR, width: screenR * 2, height: screenR * 2)
ctx.saveGState()
ctx.addEllipse(in: screenRect); ctx.clip()
ctx.translateBy(x: 0, y: screenRect.maxY + screenRect.minY)
ctx.scaleBy(x: 1, y: -1)
ctx.interpolationQuality = .high
ctx.draw(screenImage, in: screenRect)
ctx.restoreGState()
// Reflet discret sur le verre.
ctx.saveGState()
ctx.addEllipse(in: screenRect); ctx.clip()
let sheen = CGGradient(colorsSpace: nil, colors: [rgb(0xffffff, 0.10), rgb(0xffffff, 0)] as CFArray, locations: [0, 1])!
ctx.drawLinearGradient(sheen, start: CGPoint(x: screenRect.minX, y: screenRect.minY), end: CGPoint(x: screenRect.midX, y: screenRect.midY), options: [])
ctx.restoreGState()

// --- Clavier et tasse, au premier plan -------------------------------------------------------
let kb = CGRect(x: 260, y: 735, width: 560, height: 120)
shadow(22, 10, 0.25) { fill(rounded(kb, 16), rgb(0xd3d5d9)) }
for row in 0..<4 {
    for col in 0..<14 {
        let k = CGRect(x: kb.minX + 18 + CGFloat(col) * 38.5, y: kb.minY + 14 + CGFloat(row) * 25, width: 32, height: 20)
        fill(rounded(k, 4), rgb(0xf4f5f6))
    }
}
let mug = CGRect(x: 1410, y: 690, width: 100, height: 120)
ctx.setStrokeColor(rgb(0x3e6f8e)); ctx.setLineWidth(14)
ctx.strokeEllipse(in: CGRect(x: mug.maxX - 22, y: mug.minY + 26, width: 56, height: 56))
shadow(20, 10, 0.25) { fill(rounded(mug, 14), rgb(0x4a82a6)) }
fill(CGPath(ellipseIn: CGRect(x: mug.minX + 6, y: mug.minY - 8, width: mug.width - 12, height: 18), transform: nil), rgb(0x3b2a1e))

// --- Export ------------------------------------------------------------------------------------
let rep = NSBitmapImageRep(cgImage: ctx.makeImage()!)
try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: args[2]))
print("Illustration : \(args[2])")
