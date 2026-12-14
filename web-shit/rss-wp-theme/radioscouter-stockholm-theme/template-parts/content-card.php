<?php
/**
 * Inläggskort i listor och på startsidan.
 *
 * @package RadioScouter
 *
 * @param array $args {
 *     @type string $heading Rubriknivå för korttiteln, standard 'h2'.
 * }
 */

$radioscouter_heading  = isset( $args['heading'] ) && in_array( $args['heading'], array( 'h2', 'h3', 'h4' ), true ) ? $args['heading'] : 'h2';
$radioscouter_category = radioscouter_primary_category();
$radioscouter_color    = $radioscouter_category ? radioscouter_category_color( $radioscouter_category ) : 'purple';
?>

<article id="post-<?php the_ID(); ?>" <?php post_class( 'post-card' ); ?>>
	<a class="post-card-media" href="<?php the_permalink(); ?>" tabindex="-1" aria-hidden="true">
		<?php if ( has_post_thumbnail() ) : ?>
			<?php the_post_thumbnail( 'radioscouter-card', array( 'alt' => '' ) ); ?>
		<?php else : ?>
			<span class="post-card-placeholder is-color-<?php echo esc_attr( $radioscouter_color ); ?>">
				<?php echo esc_html( $radioscouter_category ? $radioscouter_category->name : get_bloginfo( 'name' ) ); ?>
			</span>
		<?php endif; ?>
	</a>

	<div class="post-card-content">
		<?php radioscouter_category_badges(); ?>

		<<?php echo $radioscouter_heading; // phpcs:ignore WordPress.Security.EscapeOutput -- vitlistad. ?> class="post-card-title">
			<a href="<?php the_permalink(); ?>"><?php the_title(); ?></a>
		</<?php echo $radioscouter_heading; // phpcs:ignore WordPress.Security.EscapeOutput -- vitlistad. ?>>

		<div class="post-card-excerpt">
			<?php the_excerpt(); ?>
		</div>

		<footer class="post-card-meta">
			<?php radioscouter_posted_on(); ?>
			<?php if ( radioscouter_option( 'read_more' ) ) : ?>
				<a href="<?php the_permalink(); ?>" class="post-card-more">
					<?php echo esc_html( radioscouter_option( 'read_more' ) ); ?> &rarr;<span class="screen-reader-text">: <?php the_title(); ?></span>
				</a>
			<?php endif; ?>
		</footer>
	</div>
</article>
