// MYT-748 error: the type isClassOf asks for has to exist. It was false.
Object? o = null;
print(o isClassOf Missing);
