@props(['href', 'icon'])
<li style="--icon: var(--icon-{{ $icon }})"><a href="{{ $href }}" @if (request()->is(ltrim($href, '/') ?: '/')) aria-current="page" @endif>{{ $slot }}</a></li>
