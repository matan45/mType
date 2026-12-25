// MYT-748 error: the type of a cast has to exist. null passed the cast.
Object? o = null;
print((Missing) o == null);
