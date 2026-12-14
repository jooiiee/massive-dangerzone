/**
 * Mobilmenyn: öppnar och stänger huvudmenyn på smala skärmar.
 *
 * @package RadioScouter
 */
( function () {
	var nav = document.getElementById( 'site-navigation' );
	var toggle = document.querySelector( '.menu-toggle' );

	if ( ! nav || ! toggle ) {
		return;
	}

	function setOpen( open ) {
		nav.classList.toggle( 'is-open', open );
		toggle.setAttribute( 'aria-expanded', open ? 'true' : 'false' );
	}

	toggle.addEventListener( 'click', function () {
		setOpen( ! nav.classList.contains( 'is-open' ) );
	} );

	// Stäng med Escape och flytta fokus tillbaka till knappen.
	document.addEventListener( 'keydown', function ( event ) {
		if ( 'Escape' === event.key && nav.classList.contains( 'is-open' ) ) {
			setOpen( false );
			toggle.focus();
		}
	} );

	// Stäng vid klick utanför menyn.
	document.addEventListener( 'click', function ( event ) {
		if ( nav.classList.contains( 'is-open' ) && ! nav.contains( event.target ) && ! toggle.contains( event.target ) ) {
			setOpen( false );
		}
	} );

	// Stäng när fönstret blir brett nog för den vanliga menyn.
	var desktop = window.matchMedia( '(min-width: 900px)' );
	var onChange = function ( event ) {
		if ( event.matches ) {
			setOpen( false );
		}
	};

	if ( desktop.addEventListener ) {
		desktop.addEventListener( 'change', onChange );
	} else if ( desktop.addListener ) {
		desktop.addListener( onChange );
	}
} )();
