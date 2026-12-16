public static native func MenuSens_SetCursorVisible(visible: Bool) -> Void
public static native func MenuSens_SetScale(scale: Uint32) -> Void

@wrapMethod(CursorGameController)
protected cb func OnInitialize() -> Bool {
  MenuSens_SetCursorVisible(false);
  return wrappedMethod();
}

@wrapMethod(CursorGameController)
protected cb func OnSetCursorVisibility(isVisible: Bool) -> Bool {
  MenuSens_SetCursorVisible(isVisible);
  return wrappedMethod(isVisible);
}
