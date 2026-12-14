callitx.init()
callitx.sendTest()

basic.showIcon(IconNames.Yes)

input.onButtonPressed(Button.A, function () {
    callitx.sendTest()
    basic.showIcon(IconNames.Yes)
})

input.onButtonPressed(Button.B, function () {
    callitx.stop()
    basic.showIcon(IconNames.No)
})
